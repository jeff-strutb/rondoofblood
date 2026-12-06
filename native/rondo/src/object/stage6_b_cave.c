/*
 * stage6_b_cave.c: stage 6's cave object (kind $24, with its partner kind $25) and the routines of sector 0A9D that lie with it (the record's
 * enemies_stage0a_temp.c and the 0A9D parts of stage06_more_c.c and leaf_c.c). The cave object is a walker with a partner in the slot after
 * it that follows its place and carries its hit box. Its states: 0 set up (starts the partner), 1 land, 2 and 3 walk and attack by
 * turns, 4 and 5 chase, 6 lunge, 7 walk and turn, 8 shout, 9 step in armour, 10 pounce, 11 broken (flashes and shoots arrows until its count
 * runs out).
 *
 * The kinds' own bytes are named below.
 */
#include "audio/audio.h"
#include "data/stage6_b_tables.h"
#include "object/object.h"
#include "object/stage6_b.h"
#include "object/stage6_b_views.h"

/* Kind $24, the cave object's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* frames it has run */
    uint8_t beat;                       /* frames left before its walk turns round, counted down (from $B0) */
    uint8_t wait;                       /* frames left of its state's wait, counted down */
    uint8_t unused;
    uint8_t way;                        /* the way it walks: a facing (1 left) */
    uint8_t above;                      /* 1 when it is above the player: the list its shout plays */
    uint8_t unused2;
    uint8_t attack;                     /* the attack it chose: 1 when the player is near in Y, 2 near in X */
    uint8_t broken_frames;              /* once broken: frames it has left, counted down */
    uint8_t moves;                      /* moves chosen, counted up (its low three bits pick the next) */
} Cave;
OBJECT_OWN_FITS(Cave);
#define CAVE_FRAMES(o) (OBJECT_OWN(Cave, o)->frames)
#define CAVE_BEAT(o) (OBJECT_OWN(Cave, o)->beat)
#define CAVE_WAIT(o) (OBJECT_OWN(Cave, o)->wait)
#define CAVE_WAY(o) (OBJECT_OWN(Cave, o)->way)
#define CAVE_ABOVE(o) (OBJECT_OWN(Cave, o)->above)
#define CAVE_ATTACK(o) (OBJECT_OWN(Cave, o)->attack)
#define CAVE_BROKEN_FRAMES(o) (OBJECT_OWN(Cave, o)->broken_frames)
#define CAVE_MOVES(o) (OBJECT_OWN(Cave, o)->moves)
/* Kind $26, the starter of kind $27: its frames to the next start. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;
} CaveStarter;
OBJECT_OWN_FITS(CaveStarter);
static inline uint16_t object_start_wait(Object *o) { return OBJECT_OWN(CaveStarter, o)->wait; }
static inline void object_set_start_wait(Object *o, uint16_t wait) { OBJECT_OWN(CaveStarter, o)->wait = wait; }

#define KIND_CAVE 0x24u
#define KIND_PARTNER 0x25u
#define KIND_STARTED 0x27u              /* what kind $26 starts */
#define KIND_ARROW 0x9Cu                /* what the broken cave object shoots */
#define SLOT_WATCHED 0x54u              /* the walkers do not land while this slot's frame is 4 */
#define FRAME_WATCHED 4u
#define SLOT_FIRST_FREE 0x30u           /* the free slots the arrows and the started objects take */
#define SLOT_END_FREE 0x40u
#define SLOT_END_STARTED 0x33u          /* kind $26 starts its object in $30 to $32 */
#define PLAYER_SLOT 0u
#define STATE_BROKEN 0x0Bu
#define STATE_SHOUT_WAIT 9u             /* the state ChooseNextMove sends it to when the player is far and the roll is even */
#define PLAYER_SUBSTATE_WATCHED 1u      /* the player's substate that sends the cave object to state 9 */
#define BROKEN_FRAMES 0x40u
#define BROKEN_ATTR 0x8Au
#define WALK_BEAT 0xB0u
#define START_WAIT 0x40u                /* its wait when it starts */
#define PROBE_HEIGHT 4u                 /* the probe height of its landing and of its walks */
#define SLOW_WITHIN 5u                  /* within this many pixels of the player along X the walk slows to that distance */
#define ATTACK_NEAR_Y 0x20u
#define ATTACK_NEAR_X 0x18u
#define CHASE_NEAR_A 0x64u
#define CHASE_FAR_B 0x78u
#define CHASE_LOSES_Y 0x40u
#define WALK_TURN_FAR 0x48u
#define MOVE_FAR_FROM_PLAYER 0x50u
#define PACE_ARMOUR 0x03u               /* the pace bits it keeps set while it steps in armour */
#define SOUND_SHOUT 0x1Fu
#define SOUND_POUNCE 0x1Au
#define SOUND_ARROW 0x15u
#define SOUND_HURT 0x12u
#define FRAME_SHOUT_A 0x26u
#define FRAME_SHOUT_B 0x2Du
#define FRAME_LUNGE 7u
#define FRAME_POUNCE_SOUND 0x0Eu
#define FRAME_POUNCE_FIRST 0x0Cu        /* the frames $0C and $0D pounce */
#define POUNCE_FRAMES 2u
#define ARROW_CUES 8u
#define HIT_LIGHT 2u                    /* a hit taken of this or more hurts the partner */
#define PARTNER_INVULNERABLE 5u
#define STATE_WALK_B 3u                 /* the walk it goes back to when it loses the player, and after a turn */
#define STATE_ATTACK_Y 4u
#define STATE_ATTACK_X 7u
#define STATE_TURNED 8u
#define STATE_ARMOUR_ENDS 5u
#define STATE_LUNGE_ENDS 4u
#define STATE_POUNCE_ENDS 4u
#define STATE_SHOUT_ENDS 7u
#define STATE_CHASE_NEAR_A 5u
#define STATE_CHASE_FAR_B 4u
#define WORK_STARTED_WAIT 0x0080u       /* kind $26's wait after it has started an object */
#define FLIP_Y_FROM 0x50u
#define FLIP_WORLD_X_FROM 0x0830u       /* the stage's X from which it flips */

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static void set_hit_box(Object *o, Stage6Box box)
{
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 0A9D:01F BreakWhenHit
 * WHAT IT DOES: An object in a state below $0B whose hit status bit 7 is set clears the object after it (its partner), stops its hit box and
 * animation, sets its broken count to $40 and enters state $0B.
 * WAITS: no.
 */
void stage6_break_when_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state >= STATE_BROKEN || (o->hit_status & 0x80u) == 0)
        return;
    object_clear(slot + 1);
    o->hitbox_on = 0;
    restart_animation(o);
    CAVE_BROKEN_FRAMES(o) = BROKEN_FRAMES;
    o->state = STATE_BROKEN;
}

/*
 * @routine 0A9D:070 StartWithPartner
 * WHAT IT DOES: Loads the object's record, sets its walk count to $B0 and its wait to $40, and starts a kind $25 object (its partner) at its
 * place in the slot after it.
 * WAITS: no.
 */
void stage6_start_with_partner(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    CAVE_BEAT(o) = WALK_BEAT;
    CAVE_WAIT(o) = START_WAIT;
    object_clear(slot + 1);
    object_start_at_place(KIND_PARTNER, slot, slot + 1);
}

/*
 * @routine 0A9D:088 StopWhenLanded
 * WHAT IT DOES: Unless slot $54's frame is 4, moves it and asks the floor (probe height 4); on landing the object's animation is reset and it
 * enters its next state.
 * WAITS: no.
 */
void stage6_stop_when_landed(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[SLOT_WATCHED].frame == FRAME_WATCHED)
        return;
    if ((object_stop_on_landing(slot, PROBE_HEIGHT, true, false) & PROBE_FLOOR) == 0)
        return;
    restart_animation(o);
    o->state++;
}

/*
 * @routine 0A9D:113 SlowToPlayer
 * WHAT IT DOES: When the player is within 5 along X, the object's X speed becomes that distance (whole pixels) and its way is the side the
 * player is on, turned round.
 * WAITS: no.
 */
void stage6_slow_to_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t distance = object_distance_x(slot).distance;

    if (distance >= SLOW_WITHIN)
        return;
    o->vx = (int16_t)(distance << 8);
    CAVE_WAY(o) = (uint8_t)((object_side_of_player(slot) & 0x01u) ^ 0x01u);
}

/*
 * @routine 0A9D:133 ChooseAttackByDistance
 * WHAT IT DOES: When the player is within $20 vertically the object resets its animation, takes attack 1 and enters state 4; else when
 * within $18 along X it resets, takes attack 2 and enters state 7.
 * WAITS: no.
 */
void stage6_choose_attack_by_distance(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_distance_y(slot).distance < ATTACK_NEAR_Y) {
        restart_animation(o);
        CAVE_ATTACK(o) = 1;
        o->state = STATE_ATTACK_Y;
        return;
    }
    if (object_distance_x(slot).distance >= ATTACK_NEAR_X)
        return;
    restart_animation(o);
    CAVE_ATTACK(o) = 2;
    o->state = STATE_ATTACK_X;
}

/*
 * @routine 0A9D:28A TurnWhenWaitEnds
 * WHAT IT DOES: Counts the wait down; at zero resets the animation, notes whether it is above the player (bit 1 of the player's side) and
 * enters state 8.
 * WAITS: no.
 */
void stage6_turn_when_wait_ends(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--CAVE_WAIT(o) != 0)
        return;
    restart_animation(o);
    CAVE_ABOVE(o) = object_side_of_player(slot) >> 1;
    o->state = STATE_TURNED;
}

/*
 * @routine 0A9D:31E StepWithArmor
 * WHAT IT DOES: Sets bits 0 and 1 of the object's pace while it steps the animation list; when the list ends it clears them, resets the
 * animation and enters state 5.
 * WAITS: no.
 */
void stage6_step_with_armor(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->pace |= PACE_ARMOUR;
    if (object_play_list(slot, stage6_armor_list()) != FRAME_LIST_ENDED)
        return;
    o->pace &= (uint8_t)~PACE_ARMOUR;
    restart_animation(o);
    o->state = STATE_ARMOUR_ENDS;
}

/*
 * @routine 0A9D:1CF ChooseNextMove
 * WHAT IT DOES: While the player is in substate 1 and $50 or more away along X and the distance sum is even, the object resets its animation
 * and enters state 9; otherwise its wait counts down and at zero it resets, picks a new wait from the distance sum and its next state by
 * its move counter (whose low three bits pick an entry of the state table), which goes up one.
 * WAITS: no.
 */
void stage6_choose_next_move(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[PLAYER_SLOT].substate == PLAYER_SUBSTATE_WATCHED &&
        object_distance_x(slot).distance >= MOVE_FAR_FROM_PLAYER &&
        (object_player_distance_sum(slot, false) & 0x01u) == 0) {
        restart_animation(o);
        o->state = STATE_SHOUT_WAIT;
        return;
    }
    if (--CAVE_WAIT(o) != 0)
        return;
    restart_animation(o);
    CAVE_WAIT(o) = stage6_move_wait(object_player_distance_sum(slot, false));
    o->state = stage6_move_state(stage6_move_pick(CAVE_MOVES(o) & 0x07u));
    CAVE_MOVES(o)++;
}

/*
 * @routine 0A9D:2A2 StepAndShout
 * WHAT IT DOES: Steps the animation list that its byte I (above the player or not) names; when the list ends it resets, enters state 7 and
 * picks a wait from the distance sum; on a new frame $26 or $2D it plays sound $1F if the object is on the first screen.
 * WAITS: no.
 */
void stage6_step_and_shout(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, stage6_shout_list(CAVE_ABOVE(o)));

    if (step == FRAME_LIST_ENDED) {
        restart_animation(o);
        o->state = STATE_SHOUT_ENDS;
        CAVE_WAIT(o) = stage6_shout_wait(object_player_distance_sum(slot, false));
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    if (o->frame == FRAME_SHOUT_A || o->frame == FRAME_SHOUT_B)
        object_sound_if_on_first_screen(SOUND_SHOUT, slot);
}

/*
 * @routine 0A9D:410 ShootArrow
 * WHAT IT DOES: Starts a kind $9C object at this object's place in the first free slot from $30, plays sound $15 if it is on the first screen,
 * gives the new object an X and Y speed (whole pixels) from the table by the cue's number and moves it once.
 * WAITS: no.
 */
void stage6_shoot_arrow(unsigned slot, unsigned cue)
{
    int found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    Object *arrow;

    if (found < 0)
        return;
    arrow = &g.objects[found];
    object_start_at_place(KIND_ARROW, slot, (unsigned)found);
    object_sound_if_on_first_screen(SOUND_ARROW, slot);
    arrow->vx = stage6_arrow_speed(cue, 0);     /* find_free emptied the slot: the fractions are 0 */
    arrow->vy = stage6_arrow_speed(cue, 1);
    object_apply_velocity((unsigned)found);
}

/*
 * @routine 0A9D:3DA FlashAndCount
 * WHAT IT DOES: The broken state: flashes the object (attribute $8A), steps the animation list, counts the broken count down and clears
 * the object at zero; while it runs, when the count equals one of eight cue values it shoots an arrow with that cue's number.
 * WAITS: no.
 */
void stage6_flash_and_count(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->sprite_attr = BROKEN_ATTR;
    (void)object_play_list(slot, stage6_flash_list());
    if (--CAVE_BROKEN_FRAMES(o) == 0) {
        object_clear(slot);
        return;
    }
    for (unsigned cue = 0; cue < ARROW_CUES; cue++) {
        if (CAVE_BROKEN_FRAMES(o) == stage6_arrow_cue(cue)) {
            stage6_shoot_arrow(slot, cue);
            return;
        }
    }
}

/*
 * @routine 0A9D:12B BounceWithHeight4
 * WHAT IT DOES: BounceAtWalls with a probe height of 4.
 * WAITS: no.
 */
void stage6_bounce_with_height_4(unsigned slot)
{
    (void)object_bounce_at_walls(slot, PROBE_HEIGHT);
}

/*
 * @routine 0A9D:0C0 WalkByPhase
 * WHAT IT DOES: A walking step for the phase (0 to 3): the phase picks an animation list and an X speed from the table; the list is
 * stepped; when a new frame comes the object slows toward the player (SlowToPlayer), turns its speed round when its way says, and moves with
 * BounceWithHeight4.
 * WAITS: no.
 */
void stage6_walk_by_phase(unsigned slot, unsigned phase)
{
    Object *o = &g.objects[slot];

    o->vx = stage6_phase_walk_speed(phase);
    if (object_play_list(slot, stage6_walk_list(phase)) != FRAME_CHANGED)
        return;
    stage6_slow_to_player(slot);
    if (CAVE_WAY(o) != 0)
        object_negate_velocity_x(slot);
    stage6_bounce_with_height_4(slot);
}

/* The two attack walkers' tail: walk, choose an attack, take the way as the facing, count the beat down and turn the way round at zero. */
static void walk_and_attack(unsigned slot, unsigned phase)
{
    Object *o = &g.objects[slot];

    stage6_walk_by_phase(slot, phase);
    stage6_choose_attack_by_distance(slot);
    o->facing_left = CAVE_WAY(o);
    if (--CAVE_BEAT(o) == 0) {
        CAVE_BEAT(o) = WALK_BEAT;
        CAVE_WAY(o) ^= 0x01u;
    }
}

/*
 * @routine 0A9D:0A0 WalkAndAttackA
 * WHAT IT DOES: WalkByPhase 0 and ChooseAttackByDistance; the object faces its way, counts its beat down and at zero resets it to $B0 and
 * turns its way round.
 * WAITS: no.
 */
void stage6_walk_and_attack_a(unsigned slot)
{
    walk_and_attack(slot, 0);
}

/*
 * @routine 0A9D:163 WalkAndAttackB
 * WHAT IT DOES: As WalkAndAttackA with phase 3.
 * WAITS: no.
 */
void stage6_walk_and_attack_b(unsigned slot)
{
    walk_and_attack(slot, 3);
}

/* The chasers' end: the object goes to state 3 when the player is $40 or more away vertically. */
static void chase_loses_player(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_distance_y(slot).distance < CHASE_LOSES_Y)
        return;
    restart_animation(o);
    o->state = STATE_WALK_B;
}

/*
 * @routine 0A9D:184 ChasePlayerA
 * WHAT IT DOES: Enters state 5 when the player is within $64 along X, walks (phase 1), takes its facing as its way, chooses its next move, and
 * goes to state 3 when the player is $40 or more away vertically.
 * WAITS: no.
 */
void stage6_chase_player_a(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_distance_x(slot).distance < CHASE_NEAR_A)
        o->state = STATE_CHASE_NEAR_A;
    stage6_walk_by_phase(slot, 1);
    CAVE_WAY(o) = o->facing_left;
    stage6_choose_next_move(slot);
    chase_loses_player(slot);
}

/*
 * @routine 0A9D:1B1 ChasePlayerB
 * WHAT IT DOES: As ChasePlayerA, but it enters state 4 when the player is $78 or more away along X and its way is its facing turned round.
 * WAITS: no.
 */
void stage6_chase_player_b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_distance_x(slot).distance >= CHASE_FAR_B)
        o->state = STATE_CHASE_FAR_B;
    stage6_walk_by_phase(slot, 1);
    CAVE_WAY(o) = (uint8_t)(o->facing_left ^ 0x01u);
    stage6_choose_next_move(slot);
    chase_loses_player(slot);
}

/*
 * @routine 0A9D:22A StepAndLunge
 * WHAT IT DOES: Steps the animation list; when it ends the object resets its animation and enters state 4; on the new frame 7 it plays
 * sound $1F (on the first screen), takes an X speed from the table by its facing and moves with BounceWithHeight4.
 * WAITS: no.
 */
void stage6_step_and_lunge(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, stage6_lunge_list());

    if (step == FRAME_LIST_ENDED) {
        restart_animation(o);
        o->state = STATE_LUNGE_ENDS;
        return;
    }
    if (step != FRAME_CHANGED || o->frame != FRAME_LUNGE)
        return;
    object_sound_if_on_first_screen(SOUND_SHOUT, slot);
    /* LIVE: the fraction is the last write of this walker's X speed (a walk's phase speed, whole, with a fraction of $80 for phases 0 and
       3, or a slowing speed, whole) */
    o->vx = (int16_t)((o->vx & 0x00FF) | (uint16_t)(uint8_t)stage6_lunge_speed(o->facing_left) << 8);
    stage6_bounce_with_height_4(slot);
}

/*
 * @routine 0A9D:366 StepAndPounce
 * WHAT IT DOES: Shows the partner its pose 3 and steps the animation list; when it ends the partner's pose becomes 2, the animation resets
 * and the object enters state 4; on the new frame $0E it plays sound $1A (on the first screen); on frames $0C and $0D it takes an X speed from the
 * table by the frame and its facing and moves with BounceWithHeight4.
 * WAITS: no.
 */
void stage6_step_and_pounce(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *partner = &g.objects[slot + 1];
    FrameStep step;
    uint8_t pounce;

    partner->touch_hit = 3;                             /* the partner's touch hurts by hit 3 during a pounce, 2 after it */
    step = object_play_list(slot, stage6_pounce_list());
    if (step == FRAME_LIST_ENDED) {
        partner->touch_hit = 2;
        restart_animation(o);
        o->state = STATE_POUNCE_ENDS;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    if (o->frame == FRAME_POUNCE_SOUND)
        object_sound_if_on_first_screen(SOUND_POUNCE, slot);
    pounce = (uint8_t)(o->frame - FRAME_POUNCE_FIRST);
    if (pounce >= POUNCE_FRAMES)
        return;
    o->vx = stage6_pounce_speed(pounce, o->facing_left);
    stage6_bounce_with_height_4(slot);
}

/*
 * @routine 0A9D:269 WalkThenTurn
 * WHAT IT DOES: Walks by phase 2, takes its facing as its way, runs TurnWhenWaitEnds, and when the player is $48 or more away along X resets its
 * animation and enters state 3.
 * WAITS: no.
 */
void stage6_walk_then_turn(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage6_walk_by_phase(slot, 2);
    CAVE_WAY(o) = o->facing_left;
    stage6_turn_when_wait_ends(slot);
    if (object_distance_x(slot).distance < WALK_TURN_FAR)
        return;
    restart_animation(o);
    o->state = STATE_WALK_B;
}

/*
 * @routine 0A9C:7F2 FaceBreakAndRun
 * @routine 0A9D:046 JumpByStateTableC
 * WHAT IT DOES: Kind $24, one frame of the cave object: its frame count goes up, it faces the player in some states, may break, and then the
 * handler its state names runs (states 0 to 11).
 * WAITS: no.
 */
void stage6_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];

    CAVE_FRAMES(o)++;
    stage6_face_the_player_in_some_states(slot);
    stage6_break_when_hit(slot);
    switch (o->state) {
    case 0: stage6_start_with_partner(slot); break;
    case 1: stage6_stop_when_landed(slot); break;
    case 2: stage6_walk_and_attack_a(slot); break;
    case 3: stage6_walk_and_attack_b(slot); break;
    case 4: stage6_chase_player_a(slot); break;
    case 5: stage6_chase_player_b(slot); break;
    case 6: stage6_step_and_lunge(slot); break;
    case 7: stage6_walk_then_turn(slot); break;
    case 8: stage6_step_and_shout(slot); break;
    case 9: stage6_step_with_armor(slot); break;
    case 10: stage6_step_and_pounce(slot); break;
    case 11: stage6_flash_and_count(slot); break;
    default: break;                             /* the table has twelve handlers: a later state is never reached */
    }
}

/*
 * @routine 0A9D:453 FollowPartner
 * WHAT IT DOES: Kind $25, the cave object's partner. In state 0 loads its record; later, a hit taken of 2 or more plays sound $12 (first screen)
 * and makes it invulnerable for 5 frames; it takes the place of the object before it, takes its hit box from the table by that object's frame, copies
 * its facing and its hit box flag, and clears itself if the object before it is not a cave object (kind $24).
 * WAITS: no.
 */
void stage6_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *before = &g.objects[slot - 1];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->hit_taken >= HIT_LIGHT) {
        object_sound_if_on_first_screen(SOUND_HURT, slot);
        o->invuln_timer = PARTNER_INVULNERABLE;
    }
    object_copy_place(slot - 1, slot);
    set_hit_box(o, stage6_partner_box(before->frame));
    o->facing_left = before->facing_left;
    o->hitbox_on = before->hitbox_on;
    if (before->kind != KIND_CAVE)
        object_clear(slot);
}

/*
 * @routine 0A9D:737 FlipBelowRow50AtRight0A9D
 * WHAT IT DOES: Clears the sprite flip unless the object is at Y $50 or more and its place in the stage (its X plus the scroll's) is $0830 or
 * more; then sets it from the table by the state.
 * WAITS: no.
 */
void stage6_flip_below_row_50_at_right(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_px_y_in_screen(o) >= FLIP_Y_FROM) {
        uint16_t world_x = (uint16_t)(scroll_level_x(0) + object_px_x(o));

        if (world_x >= FLIP_WORLD_X_FROM) {
            o->sprite_flip = stage6_flip_by_state(o->state);
            return;
        }
    }
    o->sprite_flip = 0;
}

/*
 * @routine 0A9D:5EF PlayerXInRange0A9D
 * WHAT IT DOES: Says whether the player's place across the stage (the scroll's X plus the player's X low byte, with the object's X screen byte
 * taking the high byte) lies in the stretch its start argument picks, from its low end up to below its high end.
 * WAITS: no.
 */
bool stage6_player_x_in_range(unsigned slot)
{
    const Object *o = &g.objects[slot];
    Stage6XRange range = stage6_x_range(o->start_arg);
    /* the scroll's X plus the player's X low byte, the high byte the scroll's screen plus the object's screen byte: one 16-bit sum (its low
       byte is the low bytes' sum, its high byte takes the carry, as the original's byte adds did) */
    uint16_t x = (uint16_t)(((g.x_hi_screen[0] + object_x_screen(o)) << 8) + scroll_px_in_screen(g.scroll_x[0]) + object_px_x_in_screen(&g.objects[PLAYER_SLOT]));
    uint8_t low = (uint8_t)x;
    uint8_t high = (uint8_t)(x >> 8);
    uint8_t to_high = (uint8_t)(range.to >> 8), from_high = (uint8_t)(range.from >> 8);

    if (high >= to_high)                        /* against the high end */
        return high == to_high && low < (uint8_t)range.to;
    if (high < from_high)                       /* against the low end */
        return false;
    return high != from_high || low >= (uint8_t)range.from;
}

/*
 * @routine 0A9D:5AA StartKind27InXRange0A9D
 * @routine 0A9D:5DD PlainReturn0A9D
 * @routine 0A9D:5DE StartKind27InY0A9D
 * WHAT IT DOES: Kind $26. State 0 loads the record; later it counts the 16-bit wait down and at 0, with the player inside the stretch of the
 * stage its start argument picks and an empty slot in $30 to $32, starts a kind $27 there at its place and sets its wait to $0080.
 * WAITS: no.
 */
void stage6_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];
    int started;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (object_start_wait(o) != 0) {
        object_set_start_wait(o, (uint16_t)(object_start_wait(o) - 1u));
        return;
    }
    if (!stage6_player_x_in_range(slot))
        return;
    started = object_find_free(SLOT_FIRST_FREE, SLOT_END_STARTED);
    if (started < 0)
        return;
    object_start_at_place(KIND_STARTED, slot, (unsigned)started);
    object_set_start_wait(o, WORK_STARTED_WAIT);
}

/*
 * @routine 0A9D:7EC FacePlayerThenChoose0A9D
 * WHAT IT DOES: Turns the object to face the player, clears byte D, makes the choice for the player's distance and steps the state on.
 * WAITS: no.
 */
void stage6_face_player_then_choose(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->facing_left = object_side_of_player(slot) & 0x01u;
    WALKER_PICK(o) = 0;
    stage6_choose_by_player_distance(slot);
    o->state++;
}
