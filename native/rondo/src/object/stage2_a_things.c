/*
 * stage2_a_things.c: stage 2's kinds $24 (the thing that sways, attacks and sinks), $25 (what it leaves hanging), $43 (what it
 * drops), $45 and $46 (the one that flies in and its spawner) and $48 (the scene's timers): the record's stage02_objects_a.c
 * (051C:071 on), stage02_objects_b.c and enemies_l6_stage04.c.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage2_a_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage2_a.h"

#define SLOT_FIRST_FREE 0x30u
#define SLOT_END_FREE 0x40u

/* Kind $24's own state; kind $25 (its count of frames to its end), kind $46 (its angle on its bob) and kind $48 (its count of frames
   to the stage's end) keep their one byte at its first place, and kind $25 its clock as kind $24 does. */
typedef OBJECT_OWN_VIEW {
    uint8_t first;                      /* kind $24: state 3: frames left of the sinking */
    uint8_t attack_wait;                /* cleared at each attack's end */
    uint8_t attack_next;                /* the attacks it has made: the order's place */
    uint8_t sway_moves;                 /* sideways moves made in this direction, to $20 */
    uint8_t sway_side;                  /* 0 or 1: the direction (the row of the sway speeds) */
    uint8_t unused;
    uint8_t clock;                      /* frames it has run, counted up (wraps) */
} Stage2Thing;
OBJECT_OWN_FITS(Stage2Thing);
#define THING_CLOCK(o) (OBJECT_OWN(Stage2Thing, o)->clock)
#define SWAY_MOVES(o) (OBJECT_OWN(Stage2Thing, o)->sway_moves)
#define SWAY_SIDE(o) (OBJECT_OWN(Stage2Thing, o)->sway_side)
#define ATTACK_NEXT(o) (OBJECT_OWN(Stage2Thing, o)->attack_next)
#define SINK_COUNT(o) (OBJECT_OWN(Stage2Thing, o)->first)
#define ATTACK_WAIT(o) (OBJECT_OWN(Stage2Thing, o)->attack_wait)
#define HANGING_COUNT(o) (OBJECT_OWN(Stage2Thing, o)->first)
#define BOB_ANGLE(o) (OBJECT_OWN(Stage2Thing, o)->first)
#define SCENE_COUNT(o) (OBJECT_OWN(Stage2Thing, o)->first)

static void reset_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 051C:094 SetHitBoxByFrame051B894
 * WHAT IT DOES: The hit box by the frame: none at frame 0, a long one at 5 and a longer one at 6, else the standing one.
 * WAITS: no.
 */
static void set_hitbox_by_frame(Object *o)
{
    if (o->frame == 0) {
        o->hitbox_half_w = 0;
        o->hitbox_half_h = 0;
        return;
    }
    if (o->frame == 0x05) {
        o->hitbox_dx = -0x2C;
        o->hitbox_dy = -0x08;
        o->hitbox_half_w = 0x3C;
        o->hitbox_half_h = 0x10;
    } else if (o->frame == 0x06) {
        o->hitbox_dx = -0x38;
        o->hitbox_dy = -0x08;
        o->hitbox_half_w = 0x48;
        o->hitbox_half_h = 0x10;
    } else {
        o->hitbox_dx = -0x0C;
        o->hitbox_dy = -0x10;
        o->hitbox_half_w = 0x1C;
        o->hitbox_half_h = 0x28;
    }
}

/* @routine 051C:0E7 State3WhenHit051B: under state 3, a hit goes to state 3, substate 0. */
static void state_3_when_hit(Object *o)
{
    if (o->state >= 3 || (o->hit_status & 0x80) == 0)
        return;
    o->state = 3;
    o->substate = 0;
}

/*
 * @routine 051C:10E SwayThenState2_051B
 * WHAT IT DOES: Every $40 counts of THING_CLOCK goes to state 2. Meanwhile steps its list and, on frames that step, moves sideways by
 * the speed SWAY_SIDE picks, turning every $20 moves.
 * WAITS: no.
 */
static void sway(unsigned slot, Object *o)
{
    if ((THING_CLOCK(o) & 0x3F) == 0) {
        o->state = 2;
        o->substate = 0;
        return;
    }
    if (object_play_list(slot, stage2_a_list(S2A_LIST_SWAY)) != FRAME_CHANGED)
        return;
    o->vx = (int16_t)(stage2_a_sway_speed(SWAY_SIDE(o)) << 8);
    object_apply_velocity_x(slot);
    SWAY_MOVES(o)++;
    if (SWAY_MOVES(o) < 0x20)
        return;
    SWAY_SIDE(o) ^= 0x01;
    SWAY_MOVES(o) = 0;
}

/*
 * @routine 051C:163 BySubstate051B963
 * @routine 051C:17F NextAttackFromList051B
 * @routine 051C:1A5 SubstateThreeIfNear051B
 * @routine 051C:1BD AnimateThenDropThree051B
 * @routine 051C:229 SoundThenNextSubstate051B
 * @routine 051C:232 SoundAtStepNine051B
 * WHAT IT DOES: State 2 (the attacks): substate 0 takes the next substate from the eight ATTACK_NEXT counts through (0 means state 1);
 * 1 goes to substate 3 half the time when the player is within $70, else the next; 2 steps its list and at step $0F plays
 * sound $25 and starts up to three kind $43 objects in free slots from $51, numbered 0 to 2 (the list's end is state 1); 3 plays sound $1F on the
 * first screen and goes on; 4 steps its list (the end is state 1) with sound $1A at step 9. The substate is 0 to 4: case 0 sets 0 or 1
 * (the order table holds only 0 and 1), cases 1 and 3 raise it, and cases 2 and 4 leave by the state change.
 * WAITS: no.
 */
static void attacks(unsigned slot, Object *o)
{
    FrameStep step;
    unsigned piece, number;

    switch (o->substate) {
    case 0:
        o->substate = stage2_a_attack_order(ATTACK_NEXT(o));
        ATTACK_NEXT(o)++;
        if (o->substate == 0)
            o->state = 1;
        else
            reset_animation(o);
        break;
    case 1:
        if ((next_random(&g.random) & 0x01u) != 0 && object_distance_x(slot).distance < 0x70)
            o->substate = 3;
        else
            o->substate++;
        break;
    case 2:
        step = object_play_list(slot, stage2_a_list(S2A_LIST_DROP_THREE));
        if (step == FRAME_LIST_ENDED) {
            ATTACK_WAIT(o) = 0;
            o->state = 1;
            o->substate = 0;
            break;
        }
        if (o->anim_step != 0x0F)
            break;
        sound_play(0x25);
        number = 0;
        for (piece = 0x51; piece < 0x57; piece++) {
            if (g.objects[piece].kind != 0)
                continue;
            object_clear(piece);
            object_start_at_place(0x43, slot, piece);
            g.objects[piece].start_arg = (uint8_t)number;
            if (++number == 3)
                break;
        }
        break;
    case 3:
        object_sound_if_on_first_screen(0x1F, slot);
        o->substate++;
        break;
    case 4:
        step = object_play_list(slot, stage2_a_list(S2A_LIST_SOUND_AT_NINE));
        if (step == FRAME_LIST_ENDED) {
            ATTACK_WAIT(o) = 0;
            o->state = 1;
            o->substate = 0;
            break;
        }
        if (step == FRAME_HELD || o->anim_step != 0x09)
            break;
        sound_play(0x1A);
        break;
    default:
        fprintf(stderr, "rondo: attacks (kind $24): sub-state %u is outside 0 to 4\n", (unsigned)(o->substate));
        exit(1);
    }
}

/*
 * @routine 051C:2D1 DripByWaveCounter051B
 * WHAT IT DOES: When the wave counter's low six bits match one of eight values, starts a kind $9E object in a free slot from $30
 * with the speeds of that value's row, sound $15 on the first screen, and moves it one step.
 * WAITS: no.
 */
static void drip(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned row;
    int drop;

    for (row = 0; row < 8; row++)
        if ((g.wave_counter & 0x3Fu) == stage2_a_drip_time(row))
            break;
    if (row == 8)
        return;
    drop = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    if (drop < 0)
        return;
    if (object_px_x(o) < 0x100)
        object_sound_if_on_first_screen(0x15, slot);
    object_start_at_place(0x9E, slot, (unsigned)drop);
    /* the drop is new: its speeds are whole pixels, the table's bytes */
    g.objects[drop].vx = (int16_t)(stage2_a_drip_speed(row).x << 8);
    g.objects[drop].vy = (int16_t)(stage2_a_drip_speed(row).y << 8);
    object_apply_velocity((unsigned)drop);
}

/*
 * @routine 051C:27A BySubstate051BBA7A
 * @routine 051C:290 StartFortyCountAndCountNext051B
 * @routine 051C:2A5 SinkWhileCounting051B
 * WHAT IT DOES: State 3 (hit): substate 0 takes the hit box away, restarts the animation, counts $40 and counts the state of the
 * object two slots on up; substate 1 counts out and clears the object, and until then draws it with attribute bit 4, moves it down,
 * adds 2 to its Y speed, moves it again and drips.
 * WAITS: no.
 */
static void sinking(unsigned slot, Object *o)
{
    if (o->substate == 0) {
        o->hitbox_on = 0;
        reset_animation(o);
        SINK_COUNT(o) = 0x40;
        g.objects[slot + 2u].state++;
        o->substate++;
        return;
    }
    if (o->substate != 1)
        return;
    if (--SINK_COUNT(o) == 0) {
        object_clear(slot);
        return;
    }
    o->sprite_attr |= 0x10;
    object_apply_velocity_y(slot);
    o->vy = (int16_t)(o->vy + 2);
    object_apply_velocity_y(slot);
    drip(slot);
}

/*
 * @routine 051C:071 CountBoxHitByState051B871
 * @routine 051C:0FE LoadThenPartTwoSlotsOn051B
 * WHAT IT DOES: Counts THING_CLOCK up, sets the hit box by the frame, sends a hit object to state 3, and runs the handler of its state:
 * 0 loads the record and starts a kind $25 object in the slot two on (cleared first), 1 sways, 2 attacks, 3 sinks. The state is 0 to 3:
 * the record's load makes 0 into 1, and 3 is the last (the hit sends it there, and nothing raises it).
 * WAITS: no.
 */
void stage2_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];

    THING_CLOCK(o)++;
    set_hitbox_by_frame(o);
    state_3_when_hit(o);
    switch (o->state) {
    case 0:
        object_load_record(slot);
        object_clear(slot + 2u);
        object_start_at_place(0x25, slot, slot + 2u);
        break;
    case 1: sway(slot, o); break;
    case 2: attacks(slot, o); break;
    case 3: sinking(slot, o); break;
    default:
        fprintf(stderr, "rondo: stage2_kind_24: state %u is outside 0 to 3\n", (unsigned)(o->state));
        exit(1);
    }
}

/*
 * @routine 051C:391 WaterLevelByDistance051B
 * WHAT IT DOES: Sets the water level from a table of words, by the player's distance (a quarter of it, the high nibble) and the
 * count in THING_CLOCK (its low three bits, doubled).
 * WAITS: no.
 */
static void water_level_by_distance(unsigned slot, Object *o)
{
    unsigned entry = ((object_distance_x(slot).distance >> 3) & 0x78u) + (THING_CLOCK(o) & 0x07u);

    g.level_y_word = stage2_a_water_level(entry);
}

/*
 * @routine 051C:329 ByState051BBB29
 * @routine 051C:341 LoadWithBoxAndCount051BBB41
 * @routine 051C:354 FollowTwoBelowAndStep051B
 * @routine 051C:378 RiseAndExpire051B
 * WHAT IT DOES: By state: 0 loads the record with a count of $40 and a hit box offset of -4, $20; 1 takes the place of the object
 * two slots down and steps its list; 2 takes the hit box away, sets the water level, draws with attribute bit 4 and clears the
 * object when its count runs out. The state is 0 to 2: the record's load makes 0 into 1, kind $24's sinking raises 1 to 2 once, and
 * 2 ends in clearing the object.
 * WAITS: no.
 */
void stage2_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        object_load_record(slot);
        HANGING_COUNT(o) = 0x40;
        o->hitbox_dx = -0x04;
        o->hitbox_dy = 0x20;
        break;
    case 1:
        object_copy_place(slot - 2u, slot);
        object_play_list(slot, stage2_a_list(S2A_LIST_FOLLOW_BELOW));
        break;
    case 2:
        o->hitbox_on = 0;
        water_level_by_distance(slot, o);
        o->sprite_attr |= 0x10;
        if (--HANGING_COUNT(o) == 0)
            object_clear(slot);
        break;
    default:
        fprintf(stderr, "rondo: stage2_kind_25: state %u is outside 0 to 2\n", (unsigned)(o->state));
        exit(1);
    }
}

/*
 * @routine 051C:3F1 ByState051BBBF1
 * @routine 051C:409 LaunchByStartArgAngle051B
 * @routine 051C:42E FlyUntilTerrain051B
 * @routine 051C:475 StepThenClear051BBC75
 * WHAT IT DOES: By state: 0 loads the record, moves one step by speed high bytes $F4, $DA, then sets its velocity along the angle
 * its start argument picks, at $0200; 1 steps its list and moves, and on terrain (floor or wall) stops, rises at -1, takes sprite
 * set 3 and the next state; 2 steps its list and clears the object when it ends. The state is 0 to 2 (the load makes 0 into 1, case 1
 * raises it once).
 * WAITS: no.
 */
void stage2_kind_43(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        object_load_record(slot);
        /* The object is new (its speeds are zero): it moves 12 left and 38 up, and takes its speed from the angle. */
        o->x = (o->x - (12u << 8)) & OBJ_POS_MASK;
        o->y = (o->y - (38u << 8)) & OBJ_POS_MASK;
        object_set_velocity_from_angle(o, stage2_a_launch_angle(o->start_arg), 0x0200);
        break;
    case 1:
        object_play_list(slot, stage2_a_list(S2A_LIST_FLY));
        object_apply_velocity(slot);
        if ((object_probe_terrain(PROBE_FLOOR | PROBE_WALL | PROBE_FLOOR_PUSH | PROBE_WALL_PUSH, slot, 8, PROBE_LOOK_PLAIN) & 0x03u) == 0)
            break;
        o->hitbox_on = 0;
        o->vx = 0;
        o->vy = -0x100;
        o->sprite_set = 3;
        o->frame = 0;
        reset_animation(o);
        o->state++;
        break;
    case 2:
        if (object_play_list(slot, stage2_a_list(S2A_LIST_CLEAR)) == FRAME_LIST_ENDED)
            object_clear(slot);
        break;
    default:
        fprintf(stderr, "rondo: stage2_kind_43: state %u is outside 0 to 2\n", (unsigned)(o->state));
        exit(1);
    }
}

/*
 * @routine 051C:495 SpawnWhileSlot16Absent051B
 * WHAT IT DOES: State 0 loads the record. Then, unless the object in slot $10 is a kind $24, counts the 16-bit wait (stage2_a_wait)
 * down and at zero starts a kind $46 object in a free slot from $30, waiting $C0 again.
 * WAITS: no.
 */
void stage2_kind_45(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t wait;
    int found;

    if (o->state == 0) {
        object_load_record(slot);
        return;
    }
    if (g.objects[0x10].kind == 0x24)
        return;
    wait = stage2_a_wait(o);
    if (wait != 0) {
        stage2_a_set_wait(o, (uint16_t)(wait - 1u));
        return;
    }
    found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    if (found < 0)
        return;
    object_start_at_place(0x46, slot, (unsigned)found);
    stage2_a_set_wait(o, 0x00C0);
}

/* @routine 051C:507 ScrollShortOfRightEnd051B: true when the camera is two screens or more short of the right end, or one short with its low byte under $E0. */
static bool scroll_short_of_right_end(void)
{
    uint8_t diff = (uint8_t)(scroll_limit_screen(g.scroll_x_max) - g.x_hi_screen[0]);

    if (diff >= 2)
        return true;
    if (diff == 0)
        return false;
    return scroll_px_in_screen(g.scroll_x[0]) < 0xE0;
}

/*
 * @routine 051C:521 EnterFromEdgeBySide051B
 * WHAT IT DOES: Loads the record and places the object at X $FFE0 with X speed $0140 facing left, or at X $0120 with speed $FEC0:
 * the former when the player's X low is $C0 or more, or between $40 and $C0 with the camera near its right end or the player
 * facing left. Y is the player's less $10.
 * WAITS: no.
 */
static void enter_from_edge(unsigned slot, Object *o)
{
    const Object *player = &g.objects[0];
    bool from_left;

    object_load_record(slot);
    if (object_px_x_in_screen(player) < 0x40)
        from_left = false;
    else if (object_px_x_in_screen(player) >= 0xC0)
        from_left = true;
    else
        from_left = !scroll_short_of_right_end() || player->facing_left != 0;
    if (from_left) {
        o->facing_left = 1;
        object_set_px_x(o, 0xFFE0);     /* the place's fraction stays */
        o->vx = 0x0140;
    } else {
        object_set_px_x(o, 0x0120);
        o->vx = (int16_t)0xFEC0;
    }
    object_set_px_y(o, (uint16_t)(object_px_y(player) - 0x10u));
}

/*
 * @routine 051C:4D9 StepThenByState051BBCD9
 * @routine 051C:4F2 StepListBCFE051B
 * @routine 051C:579 BobOnCosine051B
 * WHAT IT DOES: Steps its list, then by state: 0 enters from the edge by the player's side, 1 bobs: the Y speed from the cosine of
 * BOB_ANGLE at magnitude 1.0, moves, and turns the angle on by 2.
 * WAITS: no.
 */
void stage2_kind_46(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_play_list(slot, stage2_a_list(S2A_LIST_STEP_46));
    if (o->state == 0) {
        enter_from_edge(slot, o);
        return;
    }
    if (o->state != 1)
        return;
    o->vy = scale_by_cosine(BOB_ANGLE(o), 256u);
    object_apply_velocity(slot);
    BOB_ANGLE(o) = (uint8_t)(BOB_ANGLE(o) + 2u);
}

/*
 * @routine 051B:225 JumpByStateTable051B225
 * @routine 051B:23D LoadRecordA04
 * @routine 051B:241 StartPhaseWhenScrolled
 * @routine 051B:264 SetFirstObjectTimersThenCount
 * WHAT IT DOES: The scene's timers, by state: 0 loads the record; 1, once the camera is three screens along, clears slot $41, the
 * wave counter, sets SCENE_COUNT to $5B, bit 1 of the attack flags and the fade on, and goes on; 2 clears the wave counter and gives the
 * player the pose and timers of the start of play and, when SCENE_COUNT counts out, the stage's route byte, step 3 and no attack flags.
 * The state is 0 to 2 (the load makes 0 into 1, case 1 raises it once, and case 2 does not raise it).
 * WAITS: no.
 */
void stage2_kind_48(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        object_load_record(slot);
        break;
    case 1:
        if (g.x_hi_screen[0] < 3)
            break;
        object_clear(0x41);
        g.wave_counter = 0;
        SCENE_COUNT(o) = 0x5B;
        g.hit_attack_flags |= 0x02;
        g.fade_active = 1;
        o->state++;
        break;
    case 2:
        g.wave_counter = 0;
        PLAYER_PAD_FORCE_FRAMES(&g.objects[0]) = 4;
        g.start_pose = 2;
        PLAYER_PAD_FORCED(&g.objects[0]) = 0x20;
        if (--SCENE_COUNT(o) != 0)
            break;
        g.exit_route = exit_route_arrived_number(0);
        g.sub_step = 3;
        g.hit_attack_flags = 0;
        break;
    default:
        fprintf(stderr, "rondo: stage2_kind_48: state %u is outside 0 to 2\n", (unsigned)(o->state));
        exit(1);
    }
}
