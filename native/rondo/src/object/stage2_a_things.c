/*
 * stage2_a_things.c: stage 2's kinds $24 (the thing that sways, attacks and sinks), $25 (what it leaves hanging), $43 (what it
 * drops), $45 and $46 (the one that flies in and its spawner) and $48 (the scene's timers): the record's stage02_objects_a.c
 * (051C:071 on), stage02_objects_b.c and enemies_l6_stage04.c.
 */
#include "audio/audio.h"
#include "data/stage2_a_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage2_a.h"

#define SLOT_FIRST_FREE 0x30u
#define SLOT_END_FREE 0x40u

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
        o->hitbox_dx = 0xD4;
        o->hitbox_dy = 0xF8;
        o->hitbox_half_w = 0x3C;
        o->hitbox_half_h = 0x10;
    } else if (o->frame == 0x06) {
        o->hitbox_dx = 0xC8;
        o->hitbox_dy = 0xF8;
        o->hitbox_half_w = 0x48;
        o->hitbox_half_h = 0x10;
    } else {
        o->hitbox_dx = 0xF4;
        o->hitbox_dy = 0xF0;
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
 * WHAT IT DOES: Every $40 counts of work_j goes to state 2. Meanwhile steps its list and, on frames that step, moves sideways by
 * the speed work_h picks, turning every $20 moves.
 * WAITS: no.
 */
static void sway(unsigned slot, Object *o)
{
    if ((o->work_j & 0x3F) == 0) {
        o->state = 2;
        o->substate = 0;
        return;
    }
    if (object_step_frames(slot, stage2_a_bytes(S2A_LIST_SWAY)) != FRAME_CHANGED)
        return;
    o->vx_hi = stage2_a_bytes(S2A_SWAY_SPEEDS)[o->work_h];
    o->vx_lo = 0;
    object_apply_velocity_x(slot);
    o->work_g++;
    if (o->work_g < 0x20)
        return;
    o->work_h ^= 0x01;
    o->work_g = 0;
}

/*
 * @routine 051C:163 BySubstate051B963
 * @routine 051C:17F NextAttackFromList051B
 * @routine 051C:1A5 SubstateThreeIfNear051B
 * @routine 051C:1BD AnimateThenDropThree051B
 * @routine 051C:229 SoundThenNextSubstate051B
 * @routine 051C:232 SoundAtStepNine051B
 * WHAT IT DOES: State 2 (the attacks): substate 0 takes the next substate from the eight work_f counts through (0 means state 1);
 * 1 goes to substate 3 half the time when the player is within $70, else the next; 2 steps its list and at step $0F starts
 * up to three kind $43 objects in free slots from $51, numbered 0 to 2 (the list's end is state 1); 3 plays sound $1F on the
 * first screen and goes on; 4 steps its list (the end is state 1) with sound $1A at step 9.
 * WAITS: no.
 */
static void attacks(unsigned slot, Object *o)
{
    FrameStep step;
    unsigned piece, number;

    switch (o->substate) {
    case 0:
        o->substate = stage2_a_bytes(S2A_ATTACK_ORDER)[o->work_f & 0x07u];
        o->work_f++;
        if (o->substate == 0)
            o->state = 1;
        else
            reset_animation(o);
        break;
    case 1:
        if ((next_random(g.random) & 0x01u) != 0 && object_distance_x(slot).distance < 0x70)
            o->substate = 3;
        else
            o->substate++;
        break;
    case 2:
        step = object_step_frames(slot, stage2_a_bytes(S2A_LIST_DROP_THREE));
        if (step == FRAME_LIST_ENDED) {
            o->work_e = 0;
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
        step = object_step_frames(slot, stage2_a_bytes(S2A_LIST_SOUND_AT_NINE));
        if (step == FRAME_LIST_ENDED) {
            o->work_e = 0;
            o->state = 1;
            o->substate = 0;
            break;
        }
        if (step == FRAME_HELD || o->anim_step != 0x09)
            break;
        sound_play(0x1A);
        break;
    default: break;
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
        if ((g.wave_counter & 0x3Fu) == stage2_a_bytes(S2A_DRIP_TIMES)[row])
            break;
    if (row == 8)
        return;
    drop = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    if (drop < 0)
        return;
    if (o->x_hi == 0)
        object_sound_if_on_first_screen(0x15, slot);
    object_start_at_place(0x9E, slot, (unsigned)drop);
    g.objects[drop].vx_hi = stage2_a_bytes(S2A_DRIP_SPEEDS)[row << 1];
    g.objects[drop].vy_hi = stage2_a_bytes(S2A_DRIP_SPEEDS)[(row << 1) + 1u];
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
    unsigned sum;

    if (o->substate == 0) {
        o->hitbox_on = 0;
        reset_animation(o);
        o->work_d = 0x40;
        g.objects[slot + 2u].state++;
        o->substate++;
        return;
    }
    if (o->substate != 1)
        return;
    if (--o->work_d == 0) {
        object_clear(slot);
        return;
    }
    o->sprite_attr |= 0x10;
    object_apply_velocity_y(slot);
    sum = (unsigned)o->vy_lo + 2u;
    o->vy_lo = (uint8_t)sum;
    o->vy_hi = (uint8_t)(o->vy_hi + (sum > 0xFFu ? 1u : 0u));
    object_apply_velocity_y(slot);
    drip(slot);
}

/*
 * @routine 051C:071 CountBoxHitByState051B871
 * @routine 051C:0FE LoadThenPartTwoSlotsOn051B
 * WHAT IT DOES: Counts work_j up, sets the hit box by the frame, sends a hit object to state 3, and runs the handler of its state:
 * 0 loads the record and starts a kind $25 object in the slot two on (cleared first), 1 sways, 2 attacks, 3 sinks.
 * WAITS: no.
 */
void stage2_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->work_j++;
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
    default: break;
    }
}

/*
 * @routine 051C:391 WaterLevelByDistance051B
 * WHAT IT DOES: Sets the water level from a table of words, by the player's distance (a quarter of it, the high nibble) and the
 * count in work_j (its low three bits, doubled).
 * WAITS: no.
 */
static void water_level_by_distance(unsigned slot, Object *o)
{
    unsigned row = (uint8_t)(((object_distance_x(slot).distance >> 2) & 0xF0u) + ((o->work_j & 0x07u) << 1));
    const uint8_t *level = stage2_a_bytes(S2A_WATER_LEVELS) + row;

    g.level_y_word = (uint16_t)(level[0] | level[1] << 8);
}

/*
 * @routine 051C:329 ByState051BBB29
 * @routine 051C:341 LoadWithBoxAndCount051BBB41
 * @routine 051C:354 FollowTwoBelowAndStep051B
 * @routine 051C:378 RiseAndExpire051B
 * WHAT IT DOES: By state: 0 loads the record with a count of $40 and a hit box offset of -4, $20; 1 takes the place of the object
 * two slots down and steps its list; 2 takes the hit box away, sets the water level, draws with attribute bit 4 and clears the
 * object when its count runs out.
 * WAITS: no.
 */
void stage2_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        object_load_record(slot);
        o->work_d = 0x40;
        o->hitbox_dx = 0xFC;
        o->hitbox_dy = 0x20;
        break;
    case 1:
        object_copy_place(slot - 2u, slot);
        object_step_frames(slot, stage2_a_bytes(S2A_LIST_FOLLOW_BELOW));
        break;
    case 2:
        o->hitbox_on = 0;
        water_level_by_distance(slot, o);
        o->sprite_attr |= 0x10;
        if (--o->work_d == 0)
            object_clear(slot);
        break;
    default: break;
    }
}

/*
 * @routine 051C:3F1 ByState051BBBF1
 * @routine 051C:409 LaunchByStartArgAngle051B
 * @routine 051C:42E FlyUntilTerrain051B
 * @routine 051C:475 StepThenClear051BBC75
 * WHAT IT DOES: By state: 0 loads the record, moves one step by speed high bytes $F4, $DA, then sets its velocity along the angle
 * its start argument picks, at $0200; 1 steps its list and moves, and on terrain (floor or wall) stops, rises at -1, takes sprite
 * set 3 and the next state; 2 steps its list and clears the object when it ends.
 * WAITS: no.
 */
void stage2_kind_43(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        object_load_record(slot);
        o->vx_hi = 0xF4;
        o->vy_hi = 0xDA;
        object_apply_velocity(slot);
        object_set_velocity_from_angle(o, stage2_a_bytes(S2A_LAUNCH_ANGLES)[o->start_arg], 0x0200);
        break;
    case 1:
        object_step_frames(slot, stage2_a_bytes(S2A_LIST_FLY));
        object_apply_velocity(slot);
        if ((object_probe_terrain(PROBE_FLOOR | PROBE_WALL | PROBE_FLOOR_PUSH | PROBE_WALL_PUSH, slot, 8, PROBE_LOOK_PLAIN) & 0x03u) == 0)
            break;
        o->hitbox_on = 0;
        o->vx_hi = 0;
        o->vx_lo = 0;
        o->vy_hi = 0xFF;
        o->vy_lo = 0;
        o->sprite_set = 3;
        o->frame = 0;
        reset_animation(o);
        o->state++;
        break;
    case 2:
        if (object_step_frames(slot, stage2_a_bytes(S2A_LIST_CLEAR)) == FRAME_LIST_ENDED)
            object_clear(slot);
        break;
    default: break;
    }
}

/*
 * @routine 051C:495 SpawnWhileSlot16Absent051B
 * WHAT IT DOES: State 0 loads the record. Then, unless the object in slot $10 is a kind $24, counts the 16-bit wait (work_d high,
 * work_e low) down and at zero starts a kind $46 object in a free slot from $30, waiting $C0 again.
 * WAITS: no.
 */
void stage2_kind_45(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned wait;
    int found;

    if (o->state == 0) {
        object_load_record(slot);
        return;
    }
    if (g.objects[0x10].kind == 0x24)
        return;
    wait = (unsigned)(o->work_d << 8 | o->work_e);
    if (wait != 0) {
        wait--;
        o->work_e = (uint8_t)wait;
        o->work_d = (uint8_t)(wait >> 8);
        return;
    }
    found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    if (found < 0)
        return;
    object_start_at_place(0x46, slot, (unsigned)found);
    o->work_d = 0;
    o->work_e = 0xC0;
}

/* @routine 051C:507 ScrollShortOfRightEnd051B: true when the camera is two screens or more short of the right end, or one short with its low byte under $E0. */
static bool scroll_short_of_right_end(void)
{
    uint8_t diff = (uint8_t)((g.scroll_x_max >> 8) - g.x_hi_screen[0]);

    if (diff >= 2)
        return true;
    if (diff == 0)
        return false;
    return g.scroll_x_lo[0] < 0xE0;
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
    unsigned y;

    object_load_record(slot);
    if (player->x_lo < 0x40)
        from_left = false;
    else if (player->x_lo >= 0xC0)
        from_left = true;
    else
        from_left = !scroll_short_of_right_end() || player->facing_left != 0;
    if (from_left) {
        o->facing_left = 1;
        o->x_hi = 0xFF;
        o->x_lo = 0xE0;
        o->vx_hi = 0x01;
        o->vx_lo = 0x40;
    } else {
        o->x_hi = 0x01;
        o->x_lo = 0x20;
        o->vx_hi = 0xFE;
        o->vx_lo = 0xC0;
    }
    y = (unsigned)(player->y_hi << 8 | player->y_lo) - 0x10u;
    o->y_lo = (uint8_t)y;
    o->y_hi = (uint8_t)(y >> 8);
}

/*
 * @routine 051C:4D9 StepThenByState051BBCD9
 * @routine 051C:4F2 StepListBCFE051B
 * @routine 051C:579 BobOnCosine051B
 * WHAT IT DOES: Steps its list, then by state: 0 enters from the edge by the player's side, 1 bobs: the Y speed from the cosine of
 * work_d at magnitude 1.0, moves, and turns the angle on by 2.
 * WAITS: no.
 */
void stage2_kind_46(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint32_t product;

    object_step_frames(slot, stage2_a_bytes(S2A_LIST_STEP_46));
    if (o->state == 0) {
        enter_from_edge(slot, o);
        return;
    }
    if (o->state != 1)
        return;
    product = scale_by_cosine(o->work_d, 256u);
    o->vy_hi = (uint8_t)(product >> 16);
    o->vy_lo = (uint8_t)(product >> 8);
    object_apply_velocity(slot);
    o->work_d = (uint8_t)(o->work_d + 2u);
}

/*
 * @routine 051B:225 JumpByStateTable051B225
 * @routine 051B:23D LoadRecordA04
 * @routine 051B:241 StartPhaseWhenScrolled
 * @routine 051B:264 SetFirstObjectTimersThenCount
 * WHAT IT DOES: The scene's timers, by state: 0 loads the record; 1, once the camera is three screens along, clears slot $41, the
 * wave counter, sets work_d to $5B, bit 1 of the attack flags and the fade on, and goes on; 2 clears the wave counter and gives the
 * player the pose and timers of the start of play and, when work_d counts out, the stage's route byte, step 3 and no attack flags.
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
        o->work_d = 0x5B;
        g.hit_attack_flags |= 0x02;
        g.fade_active = 1;
        o->state++;
        break;
    case 2:
        g.wave_counter = 0;
        g.objects[0].work_e = 4;
        g.start_pose = 2;
        g.objects[0].work_f = 0x20;
        if (--o->work_d != 0)
            break;
        g.stage_field_8c = 0x80;
        g.sub_step = 3;
        g.hit_attack_flags = 0;
        break;
    default: break;
    }
}
