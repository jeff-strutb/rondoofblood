/*
 * stage6_b_walker.c: the routines of sector 0A9E (the record's stage06_more_c.c, leaf_c.c, enemies_stage0a_temp.c, enemies_common_temp.c and
 * stage0608_entries_c.c, 0A9E:078 to 0A9E:785) that the kinds of that sector use: the walker that approaches, backs away and jumps (kinds
 * $2C and $2D, whose handlers are part A's), the thrower of knives (kind $30), and the waits and throws they share.
 *
 * The kinds' own bytes are named below.
 */
#include "data/stage6_b_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage6.h"
#include "object/stage6_b.h"
#include "object/stage6_b_views.h"

/* The walker (kinds $2C and $2D; stage6_b_views.h has the bytes the files of the stage share): */
#define WALKER_REPEATS(o) (OBJECT_OWN(Stage6Walker, o)->repeats)
/* The thrower of knives (kind $30), and the group of knives it starts: its timers (stage6.h's Stage6Thrower names its throws, and
   the same first and last slots of its group). */
typedef OBJECT_OWN_VIEW {
    uint16_t timer;                     /* frames to its next move */
    uint16_t angle_wait;                /* frames to its next turn */
} ThrowerTimers;
OBJECT_OWN_FITS(ThrowerTimers);
static inline uint16_t object_thrower_timer(Object *o) { return OBJECT_OWN(ThrowerTimers, o)->timer; }
static inline void object_set_thrower_timer(Object *o, uint16_t timer) { OBJECT_OWN(ThrowerTimers, o)->timer = timer; }
static inline uint16_t object_thrower_angle_wait(Object *o) { return OBJECT_OWN(ThrowerTimers, o)->angle_wait; }
static inline void object_set_thrower_angle_wait(Object *o, uint16_t wait) { OBJECT_OWN(ThrowerTimers, o)->angle_wait = wait; }
#define GROUP_LEADER(o) (OBJECT_OWN(Stage6Thrower, o)->first)    /* the slot of the knife thrower that leads the group */
#define GROUP_LAST(o) (OBJECT_OWN(Stage6Thrower, o)->last)       /* the last slot of the group */

#define KIND_KNIFE 0x30u                /* what the thrower starts, in the slots after it */
#define KIND_BONE 0x2Du                 /* what a walker's attack throws */
#define SLOT_FIRST_FREE 0x30u           /* the free slots they take: $30 to $3F */
#define SLOT_END_FREE 0x40u
#define STATE_WALK_NEAR 3u
#define STATE_WALK_FAR 2u
#define STATE_STAND 4u
#define STATE_TURN 5u
#define STATE_ATTACKED 3u
#define HITBOX_ON 2u                    /* the value of the hit box flag that tests it */
#define STATE_PAUSED 2u
#define STATE_ANGLE_PICKED 3u
#define WALK_COUNT_RESET 4u             /* the walk count SetWorkD4 gives */
#define PROBE_HEIGHT_LEDGE 8u           /* the ledge and wall probe's height */
#define PROBE_HEIGHT_HOP 0x0Au
#define LIFT_NIBBLE 0x0Fu
#define LIFT_SHIFT 4u
#define TILE_FLOOR_ANY 0x01u            /* the attribute bit of a column that has floor */
#define APPROACH_NEAR 0x4Cu             /* a walker this close to the player (pixels) stops approaching */
#define BACK_AWAY_FAR 0x6Cu             /* and one this far stops backing away */
#define LIST_WALK 0u                    /* the numbers of the lists FacePlayerPlayList plays */
#define LIST_ATTACK 1u
#define LIST_JUMP 2u
#define LIST_LAND 3u
#define FRAME_BONE_THROWN 0x59u         /* the frame of its attack that throws the bone */
#define JUMP_SPEED_Y (-0x0300)          /* 8.8: a jump rises at 3 pixels a frame */
#define SCREEN 0x100u                   /* the pixels of a screen along one axis */
#define SCREEN_HALF 0x80u               /* the pixel of a screen from which its right half starts */
#define THROWER_FIRST_NUMBER 1u         /* the start argument of the first knife of a group; the knives are numbered on */
#define COUNT_BIT 0x80u                 /* the stream's start argument of a thrower has this bit set when it starts no knives */
#define LOADED_WAIT 0x50u
#define FRAME_BOX_END 0x86u

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 0A9E:078 SetWorkD4_0A9E
 * WHAT IT DOES: Sets byte D to 4.
 * WAITS: no.
 */
void stage6_set_work_d4(unsigned slot)
{
    WALKER_PICK(&g.objects[slot]) = WALK_COUNT_RESET;
}

/*
 * @routine 0A9E:07E SetSpeedByFacingAndStep0A9E
 * WHAT IT DOES: Sets the object's X and Y speeds from the record of the table its facing and byte D pick, then steps the state on.
 * WAITS: no.
 */
void stage6_set_speed_by_facing_and_step(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6Velocity speed = stage6_facing_speed(o->facing_left, WALKER_PICK(o));

    o->vx = speed.vx;
    o->vy = speed.vy;
    o->state++;
}

/*
 * @routine 0A9E:125 LoadWaitAndClearWork0A9E
 * WHAT IT DOES: Loads the object's record, sets a wait of $50 in byte D and clears bytes E and F.
 * WAITS: no.
 */
void stage6_load_wait_and_clear_work(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    WALKER_PICK(o) = LOADED_WAIT;
    WALKER_WAY(o) = 0;
    WALKER_ATTACKS(o) = 0;
}

/*
 * @routine 0A9E:159 WalkByWorkE0A9E
 * WHAT IT DOES: Faces the player and plays frame list 0; as each step begins, takes the X speed byte E picks ($FC left, $04 right) and moves
 * across.
 * WAITS: no.
 */
void stage6_walk_by_way(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (stage6_face_player_play_list(slot, LIST_WALK) != FRAME_CHANGED)
        return;
    o->vx = stage6_walk_way_speed(WALKER_WAY(o));       /* this kind's other X write (its jump) is a whole part too, and it is never negated: the fraction is 0 */
    object_apply_velocity_x(slot);
}

/*
 * @routine 0A9E:1E9 StopAtLedgeOrWall0A9E
 * WHAT IT DOES: Probes the floor (height 8): with floor under all three columns and no wall, counts the walk down and at 0 restarts the
 * animation in state 4; off a ledge or at a wall restarts it in state 5, substate 0.
 * WAITS: no.
 */
void stage6_stop_at_ledge_or_wall(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_probe_terrain(PROBE_FLOOR | PROBE_FLOOR_PUSH, slot, PROBE_HEIGHT_LEDGE, PROBE_LOOK_PLAIN);
    if ((g.tile_hit[0] & g.tile_hit[1] & g.tile_hit[2] & TILE_FLOOR_ANY) != 0) {
        if ((object_probe_terrain(PROBE_WALL | PROBE_WALL_PUSH, slot, PROBE_HEIGHT_LEDGE, PROBE_LOOK_PLAIN) & PROBE_WALL) == 0) {
            if (--WALKER_PICK(o) == 0) {
                restart_animation(o);
                o->state = STATE_STAND;
            }
            return;
        }
    }
    restart_animation(o);                       /* a ledge or a wall */
    o->substate = 0;
    o->state = STATE_TURN;
}

/*
 * @routine 0A9E:13F ApproachUntilNear0A9E
 * WHAT IT DOES: Walks toward the player (byte E from his side); closer than $4C pixels it goes to state 3; then checks the ground ahead.
 * WAITS: no.
 */
void stage6_approach_until_near(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage6_walk_by_way(slot);
    WALKER_WAY(o) = object_left_of_player(slot);
    if (object_distance_x(slot).distance < APPROACH_NEAR)
        o->state = STATE_WALK_NEAR;
    stage6_stop_at_ledge_or_wall(slot);
}

/*
 * @routine 0A9E:22C BackAwayUntilFar0A9E
 * WHAT IT DOES: Walks away from the player (byte E the other side); $6C pixels or more away it goes to state 2; then checks the ground ahead.
 * WAITS: no.
 */
void stage6_back_away_until_far(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage6_walk_by_way(slot);
    WALKER_WAY(o) = (uint8_t)(object_left_of_player(slot) ^ 0x01u);
    if (object_distance_x(slot).distance >= BACK_AWAY_FAR)
        o->state = STATE_WALK_FAR;
    stage6_stop_at_ledge_or_wall(slot);
}

/*
 * @routine 0A9E:248 AttackListSpawn2D0A9E
 * WHAT IT DOES: Faces the player and plays frame list 1; at a new step on frame $59 on the first screen starts a kind $2D in a free slot from
 * $30; when the list ends, or a step begins off the first screen, restarts the animation in state 3 and takes the next of four waits for byte D
 * by the start argument.
 * WAITS: no.
 */
void stage6_attack_list_spawn_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = stage6_face_player_play_list(slot, LIST_ATTACK);
    int bone;

    if (step != FRAME_LIST_ENDED) {
        if (step != FRAME_CHANGED)
            return;
        if (object_px_x(o) < SCREEN && object_px_y(o) < SCREEN) {      /* on the first screen: frame $59 throws a bone */
            if (o->frame != FRAME_BONE_THROWN)
                return;
            bone = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
            if (bone >= 0)
                object_start_at_place(KIND_BONE, slot, (unsigned)bone);
            return;
        }
    }
    restart_animation(o);
    o->state = STATE_ATTACKED;
    WALKER_ATTACKS(o)++;
    WALKER_PICK(o) = stage6_attack_wait(o->start_arg, WALKER_ATTACKS(o));
}

/*
 * @routine 0A9E:297 RunBySubstate0A9E_297
 * WHAT IT DOES: Runs the handler of the object's substate: 0 jumps after its list, 1 lands (part A's), 2 plays its list and goes to state 3.
 * WAITS: no.
 */
void stage6_kind_2c_run_by_substate(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: stage6_jump_after_list(slot); break;
    case 1: stage6_land_then_substate_on(slot); break;
    case 2: stage6_list_then_state_3(slot); break;
    default: stage6_past_the_table("stage6_kind_2c_run_by_substate", (unsigned)g.objects[slot].substate, 3); break;
    }
}

/*
 * @routine 0A9E:2AF JumpAfterList0A9E
 * WHAT IT DOES: Faces the player and plays frame list 2; when it ends, jumps: with its start argument set toward the screen's middle (by bit 7
 * of its X), else the way of byte E, reversed one time in four; X speed $FE or $02, Y speed $FD00, then the next substate.
 * WAITS: no.
 */
void stage6_jump_after_list(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned way;

    if (stage6_face_player_play_list(slot, LIST_JUMP) != FRAME_LIST_ENDED)
        return;
    if (o->start_arg != 0) {
        way = (object_px_x(o) & SCREEN_HALF) == 0;                               /* toward the middle of the screen */
    } else {
        way = WALKER_WAY(o);
        if ((object_player_distance_sum(slot) & 0x03u) == 0)
            way ^= 0x01u;
    }
    o->vx = stage6_jump_speed(way);
    o->vy = JUMP_SPEED_Y;
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 0A9E:304 ListThenState3_0A9E
 * WHAT IT DOES: Faces the player and plays frame list 3; when it ends restarts the animation in state 3, substate 0.
 * WAITS: no.
 */
void stage6_list_then_state_3(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (stage6_face_player_play_list(slot, LIST_LAND) != FRAME_LIST_ENDED)
        return;
    o->state = STATE_ATTACKED;
    restart_animation(o);
    o->substate = 0;
}

/*
 * @routine 0A9E:4C3 HopAndSettle
 * WHAT IT DOES: An object with a state and on the first screen's rows is lifted by sixteen times its start argument, moved by its Y speed, given
 * gravity and asked for the floor (probe height $0A, lifting it out of the floor): on floor its Y speed is stopped; then it is put back down
 * by the same lift.
 * WAITS: no.
 */
void stage6_hop_and_settle(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned lift;

    if (o->state == 0 || object_px_y(o) >= SCREEN)
        return;
    lift = (o->start_arg & LIFT_NIBBLE) << LIFT_SHIFT;      /* the original keeps start argument times 16 in a byte: its low nibble times 16 */
    object_set_px_y(o, (uint16_t)(object_px_y(o) + lift));
    object_apply_velocity_y(slot);
    object_apply_gravity(slot);
    if (object_probe_terrain(PROBE_FLOOR | PROBE_FLOOR_PUSH, slot, PROBE_HEIGHT_HOP, PROBE_LOOK_PLAIN) & PROBE_FLOOR)
        o->vy = 0;
    object_set_px_y(o, (uint16_t)(object_px_y(o) - lift));
}

/*
 * @routine 0A9E:51B SetHitboxByFrame
 * WHAT IT DOES: Turns the object's hit box on and sets its X offset from the table by its frame less $80; from frame $86 on, the hit box goes off
 * and the offset 0.
 * WAITS: no.
 */
void stage6_set_hitbox_by_frame(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->hitbox_on = HITBOX_ON;
    if (o->frame >= FRAME_BOX_END) {
        o->hitbox_on = 0;
        o->hitbox_dx = 0;
        return;
    }
    o->hitbox_dx = stage6_hitbox_dx(o->frame);
}

/*
 * @routine 0A9E:53F StartKnifeThrower
 * WHAT IT DOES: Loads the object's record. If its start argument is a count (bit 7 clear) and it is not a knife another thrower started, it starts
 * that many kind $30 objects after it, each numbered from 1 up, each remembering this object's slot and its last slot; then the count loses bit 7, its low bit decides the facing,
 * and the throw, the timers and the angle are picked (ThrowByNextKind, PickTimersAtRandom, PickAngleAtRandom).
 * WAITS: no.
 */
void stage6_start_knife_thrower(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned knife = slot + 1;
    unsigned number = THROWER_FIRST_NUMBER;

    (void)object_load_record(slot);
    if ((o->start_arg & COUNT_BIT) == 0 && GROUP_LEADER(o) == 0) {      /* a knife a thrower started has its leader's slot: it starts none */
        GROUP_LEADER(o) = (uint8_t)slot;
        GROUP_LAST(o) = (uint8_t)(slot + o->start_arg);
        do {
            Object *k;

            if (knife >= OBJECT_END)
                break;
            object_clear(knife);
            object_start_at_place(KIND_KNIFE, slot, knife);
            k = &g.objects[knife];
            k->start_arg = (uint8_t)number;
            GROUP_LEADER(k) = (uint8_t)slot;
            GROUP_LAST(k) = GROUP_LAST(o);
            number++;
            knife++;
        } while (--o->start_arg != 0);
    }
    o->start_arg &= (uint8_t)~COUNT_BIT;
    o->facing_left = (uint8_t)((o->start_arg & 0x01u) ^ 0x01u);
    stage6_throw_by_next_kind(slot);
    stage6_pick_timers_at_random(slot);
    stage6_pick_angle_at_random(slot);
}

/*
 * @routine 0A9E:591 ThrowByNextKindB
 * WHAT IT DOES: Moves the object one step along a velocity built from its start argument (bit 0 picks the X speed from a table, the low nibble
 * times 16, negated, is the Y speed), then clears both speeds' whole parts again.
 * WAITS: no.
 */
void stage6_throw_by_next_kind(unsigned slot)
{
    Object *o = &g.objects[slot];

    /* the slot was emptied when it was started (the stream or object_clear): the speeds' fractions are 0, and the two writes are the only
       ones before the moves */
    o->vx = stage6_throw_speed(o->start_arg & 0x01u);
    o->vy = (int16_t)((int8_t)(0u - ((o->start_arg & LIFT_NIBBLE) << LIFT_SHIFT)) * 256);     /* the original negates the byte: the whole part of the Y speed */
    object_apply_velocity(slot);
    o->vx = 0;
    o->vy = 0;
}

/*
 * @routine 0A9E:5B6 PickTimersAtRandomB
 * WHAT IT DOES: Gives the object its timer pair from a table of four pairs, the pair picked by two random bits.
 * WAITS: no.
 */
void stage6_pick_timers_at_random(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned pair = next_random(&g.random) & 0x03u;

    object_set_thrower_timer(o, stage6_timer(pair));
}

/*
 * @routine 0A9E:5D2 PickAngleAtRandomB
 * WHAT IT DOES: Gives the object its angle pair from a table of four pairs, the pair picked by two random bits.
 * WAITS: no.
 */
void stage6_pick_angle_at_random(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned pair = next_random(&g.random) & 0x03u;

    object_set_thrower_angle_wait(o, stage6_angle(pair));
}

/*
 * @routine 0A9E:5F5 CountDownThenAdvance
 * WHAT IT DOES: A 16-bit wait (byte D high, byte E low): while it is not zero it counts down; at zero it picks new timers, stops the animation
 * and enters state 2.
 * WAITS: no.
 */
void stage6_count_down_then_advance(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_thrower_timer(o) != 0) {
        object_set_thrower_timer(o, (uint16_t)(object_thrower_timer(o) - 1u));
        return;
    }
    stage6_pick_timers_at_random(slot);
    restart_animation(o);
    o->state = STATE_PAUSED;
}

/*
 * @routine 0A9E:61E CountDownAngleThenAdvance
 * WHAT IT DOES: With the object's X screen byte 0, a 16-bit wait (byte F high, byte G low) counts down; at zero it picks a new angle, stops the
 * animation, clears the substate and enters state 3.
 * WAITS: no.
 */
void stage6_count_down_angle_then_advance(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_px_x(o) >= SCREEN)
        return;
    if (object_thrower_angle_wait(o) != 0) {
        object_set_thrower_angle_wait(o, (uint16_t)(object_thrower_angle_wait(o) - 1u));
        return;
    }
    stage6_pick_angle_at_random(slot);
    restart_animation(o);
    o->substate = 0;
    o->state = STATE_ANGLE_PICKED;
}

/*
 * @routine 0A9E:5EE CountBothWaits
 * WHAT IT DOES: Runs both waits, CountDownThenAdvance and CountDownAngleThenAdvance.
 * WAITS: no.
 */
void stage6_count_both_waits(unsigned slot)
{
    stage6_count_down_then_advance(slot);
    stage6_count_down_angle_then_advance(slot);
}

/*
 * @routine 0A9E:684 RunBySubstate0A9E_684
 * WHAT IT DOES: Runs the handler of the object's substate: 0 picks a move at random, 1 throws a kind and 2 plays a list (part A's), 3 repeats
 * or stands.
 * WAITS: no.
 */
void stage6_kind_30_run_by_substate(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: stage6_pick_move_at_random(slot); break;
    case 1: stage6_throw_picked_kind(slot); break;
    case 2: stage6_play_list_by_work_ij(slot); break;
    case 3: stage6_repeat_or_stand(slot); break;
    default: stage6_past_the_table("stage6_kind_30_run_by_substate", (unsigned)g.objects[slot].substate, 4); break;
    }
}

/*
 * @routine 0A9E:785 RepeatOrStand0A9E
 * WHAT IT DOES: Counts the repeats down: while they run, restarts the animation in substate 1; when they end, stands (part A's).
 * WAITS: no.
 */
void stage6_repeat_or_stand(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--WALKER_REPEATS(o) == 0) {
        stage6_stand_in_state_1(slot);
        return;
    }
    restart_animation(o);
    o->substate = 1;
}
