/*
 * stage12_lead.c: stage 12's kind $2C (the lead boss, in slot $10, which walks, spits, throws bursts, charges, and leaves a trail of
 * angles its eight streamers follow), kind $2D (the streamers) and kind $2F (its spit). Written
 * from the assembly (asm/rondo/object: calls_b*.s, leaf_b*.s, jump_tables_b.s, hit_checks_b.s, stage0c_objects_c.s). Stage 10's lead (object/stage10_g4.c) is a creature of the same make with other numbers.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio.h"
#include "data/stage12_more_tables.h"
#include "math/math.h"
#include "object/stage12_more.h"
#include "player/player.h"
#include "system/channels.h"

#define LEAD_SLOT 0x10u                 /* the lead's slot */
#define LEAD_KIND 0x2Cu
#define STREAMER_KIND 0x2Du
#define STREAMERS 8u
#define KIND_SPIT 0x2Fu
#define KIND_SCATTER 0x2Eu
#define KIND_THREE 0x30u
#define FREE_FIRST 0x30u                /* the free slots the kinds start things in: $30 to $3F */
#define FREE_END 0x40u
#define SPIT_SLOT 0x50u
#define TRAIL_BYTES 57u                 /* the streamers' largest lag is 56 (the lag table: 0, 8, 16 ... 56), so a trail of 57 angles holds every angle read */
#define TRAIL_START_ANGLE 0xC0u

#define STATE_LOAD 0
#define STATE_LAND 1
#define STATE_STALK 2
#define STATE_RETREAT 3
#define STATE_TURN 4
#define STATE_CHARGE 5
#define STATE_DEAD 6

/* The lead's own state (kind $2C in slot $10); the streamers read its angle and its mode. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it points; the trail's source */
    uint16_t bob;                       /* places 1 and 2 (work_e high, work_f low): its bob, 8.8; the whole part joins the angle in the trail */
    uint8_t phase;                      /* place 3 (work_g): the angle its bob's cosine is taken of */
    uint8_t frames;                     /* place 4 (work_h): counts every frame */
    uint8_t way;                        /* place 5 (work_i): which of the two walk speeds */
    uint8_t unused_6;                   /* place 6 (work_j) */
    uint8_t count;                      /* place 7 (work_k): frames to the next turn; halved by a charge */
    uint8_t steps;                      /* place 8 (work_l): a count of the turn's moves, then of its death */
    uint8_t mode;                       /* place 9 (work_m): 1 while it aims, 0 otherwise: the streamers go on by it */
    uint8_t moves;                      /* place 10 (work_n): the moves its turns have made: picks the next */
    uint8_t dissolve;                   /* place 11 (work_o): its dissolve's step */
    uint8_t hits;                       /* place 12 (work_p): the charges it has made */
} Stage12Lead;
OBJECT_OWN_FITS(Stage12Lead);

/* A streamer's own state (kind $2D). */
typedef OBJECT_OWN_VIEW {
    uint8_t index;                      /* place 0 (work_d): its number, 0 to 7 */
    uint8_t angle;                      /* place 1 (work_e): the angle it flies along */
    uint8_t unused_2_3[2];              /* places 2 and 3 (work_f, work_g) */
    uint8_t count;                      /* place 4 (work_h): frames of its turn */
    uint16_t speed;                     /* place 5 (work_i): its speed in pixels a frame, 8.8 (wraps at 256 pixels as the original's byte did) */
} Stage12Streamer;
OBJECT_OWN_FITS(Stage12Streamer);

/* A scatterer of kind $30 (slot $30 on) takes its number as its start argument; nothing else of its own is set here. */

/* The trail of angles the lead leaves, newest first, which the streamers read at their lags. */
static uint8_t trail[TRAIL_BYTES];

static Stage12Lead *lead_of(unsigned slot)
{
    return OBJECT_OWN(Stage12Lead, &g.objects[slot]);
}

static Stage12Streamer *streamer_of(unsigned slot)
{
    return OBJECT_OWN(Stage12Streamer, &g.objects[slot]);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* ---- what its states share ---- */

#define WALK_HEIGHT 4u                  /* the probe's height of its landings and walls */
#define WALK_WALL_REQUEST 0x02u
#define LAND_FLOOR_Y 0xA4u
#define LAND_REQUEST 0x22u
#define STEER_RATE 8u
#define BOB_SPEED 0x00C0u               /* the amplitude of its bob, 8.8 */
#define BOB_PHASE_STEP 4u
#define FACE_MASK 0x03u                 /* it faces the player each fourth frame */

/*
 * @routine 12DC:45C MoveBounceOffWall12DC
 * WHAT IT DOES: It moves along X; where the wall ahead of its way is (the probe's columns on that side) it turns its X speed round and
 * moves back.
 * WAITS: no.
 */
static void move_bounce_off_wall(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned ahead;

    object_apply_velocity_x(slot);
    (void)object_probe_terrain(WALK_WALL_REQUEST, slot, WALK_HEIGHT, PROBE_LOOK_PLAIN);
    ahead = o->vx < 0 ? 0u : 2u;
    if (((g.tile_hit[ahead] | g.tile_hit[ahead + 1u]) & PROBE_WALL) == 0)
        return;
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
}

/*
 * @routine 12DC:440 WalkByTable12DC
 * WHAT IT DOES: Its walking list plays (whatever it answers); its X speed is the table's for its way (0 or 1) and it moves, turning at
 * a wall.
 * WAITS: no.
 */
static void walk_by_table(unsigned slot)
{
    (void)object_play_list(slot, stage12_lead_walk_list());
    g.objects[slot].vx = stage12_lead_walk_speed(lead_of(slot)->way);
    move_bounce_off_wall(slot);
}

/*
 * @routine 12DC:4A8 WaveAccumulate12DC
 * WHAT IT DOES: Its bob takes the cosine of its phase at the amplitude $00C0 (8.8); the phase goes on by 4, and when it passes $FF the
 * bob is 0 again.
 * WAITS: no.
 */
static void wave_accumulate(unsigned slot)
{
    Stage12Lead *l = lead_of(slot);

    l->bob = (uint16_t)(l->bob + scale_by_cosine(l->phase, BOB_SPEED));
    if (l->phase >= 0x100u - BOB_PHASE_STEP)          /* the phase passes $FF with this step: the old value is $FC or more */
        l->bob = 0;
    l->phase = (uint8_t)(l->phase + BOB_PHASE_STEP);
}

/*
 * @routine 12DC:491 SteerAndBob12DC
 * WHAT IT DOES: Its angle turns 8 toward the angle its facing names (0 or $80) and its bob takes a step (WaveAccumulate12DC).
 * WAITS: no.
 */
static void steer_and_bob(unsigned slot)
{
    Stage12Lead *l = lead_of(slot);

    l->angle = turn_angle_toward(l->angle, stage12_lead_facing_angle(g.objects[slot].facing_left), STEER_RATE);
    wave_accumulate(slot);
}

/*
 * @routine 12DC:4DB CountToState4_12DC
 * WHAT IT DOES: Its count runs down; at zero it is $80 again, its charge count 0, and it is in state 4 (substate 0): true.
 * WAITS: no.
 */
static bool count_to_turn(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Lead *l = lead_of(slot);

    if (l->count != 0) {
        l->count--;
        return false;
    }
    l->hits = 0;
    l->count = 0x80;
    o->state = STATE_TURN;
    o->substate = 0;
    return true;
}

/*
 * @routine 12DC:3F4 FallToFloorA4_12DC
 * WHAT IT DOES: It asks the terrain (floor and wall pushes, height 4), moves, and gravity pulls; at Y $A4 or below (the low byte)
 * it is held at $A4: true.
 * WAITS: no.
 */
static bool fall_to_floor(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_probe_terrain(LAND_REQUEST, slot, WALK_HEIGHT, PROBE_LOOK_PLAIN);
    object_apply_velocity(slot);
    object_apply_gravity(slot);
    /* the original tests and writes the Y's low byte alone (calls_b36.c FallToFloorA4_12DC: y_lo < $A4, then y_lo = $A4) */
    if (object_px_y_in_screen(o) < LAND_FLOOR_Y)
        return false;
    object_set_px_y_in_screen(o, LAND_FLOOR_Y);
    return true;
}

/* ---- states 0 to 3 ---- */

/*
 * @routine 12DC:3A8 LoadWithEightStreamers12DC
 * WHAT IT DOES: State 0. Its record, a count of $80, its angle $C0, the whole trail filled with $C0, and eight kind $2D streamers in the
 * next eight slots (cleared first) at its place, numbered 0 to 7.
 * WAITS: no.
 */
static void lead_load(unsigned slot, Object *o)
{
    Stage12Lead *l = lead_of(slot);

    (void)object_load_record(slot);
    l->count = 0x80;
    l->angle = TRAIL_START_ANGLE;
    memset(trail, TRAIL_START_ANGLE, sizeof trail);
    for (unsigned n = 0; n < STREAMERS; n++) {
        unsigned to = slot + 1u + n;

        object_clear(to);
        object_start_at_place(STREAMER_KIND, slot, to);
        streamer_of(to)->index = (uint8_t)n;
    }
    (void)o;
}

/*
 * @routine 12DC:3DC LandThenHittable12DC
 * WHAT IT DOES: State 1. Its bob steps; on each fourth frame of its count it falls to the floor, and on landing it is hit-tested ($02)
 * and in state 2.
 * WAITS: no.
 */
static void lead_land(unsigned slot, Object *o)
{
    wave_accumulate(slot);
    if ((lead_of(slot)->frames & FACE_MASK) != 0)
        return;
    if (!fall_to_floor(slot))
        return;
    o->hitbox_on = 2;
    o->state++;
}

/*
 * @routine 12DC:413 StalkNear12DC
 * @routine 12DC:50F FaceByBitThenNear12DC
 * WHAT IT DOES: State 2. It walks and steers; its way is its facing, and each fourth frame it faces the player. The count runs; with the
 * player nearer than $50 across it is in state 3.
 * WAITS: no.
 */
static void lead_stalk(unsigned slot, Object *o)
{
    Stage12Lead *l = lead_of(slot);

    walk_by_table(slot);
    steer_and_bob(slot);
    l->way = o->facing_left;
    if ((l->frames & FACE_MASK) == 0)
        o->facing_left = object_left_of_player(slot);
    if (count_to_turn(slot))
        return;
    if (object_distance_x(slot).distance >= 0x50)
        return;
    o->state = STATE_RETREAT;
}

/*
 * @routine 12DC:4F7 RetreatFar12DC
 * @routine 12DC:50A FaceIfThenAttack12DC
 * WHAT IT DOES: State 3. It walks and steers; its way is the other of its facing, and each fourth frame it faces the player. The count
 * runs; with the player at least $70 across it is in state 2.
 * WAITS: no.
 */
static void lead_retreat(unsigned slot, Object *o)
{
    Stage12Lead *l = lead_of(slot);

    walk_by_table(slot);
    steer_and_bob(slot);
    l->way = (uint8_t)(o->facing_left ^ 0x01u);
    if ((l->frames & FACE_MASK) == 0)
        o->facing_left = object_left_of_player(slot);
    if (count_to_turn(slot))
        return;
    if (object_distance_x(slot).distance < 0x70)
        return;
    o->state = STATE_STALK;
}

/* ---- state 4: its moves ---- */

/*
 * @routine 12DC:548 NextSubstateOfEight12DC
 * WHAT IT DOES: Substate 0. Its animation starts over, its charge count is 0, and its substate is the next move of a cycle of eight
 * (the table, by the moves it has made), which counts on.
 * WAITS: no.
 */
static void moves_next(unsigned slot, Object *o)
{
    Stage12Lead *l = lead_of(slot);

    restart_animation(o);
    l->hits = 0;
    o->substate = stage12_lead_cycle(l->moves & 0x07u);
    l->moves++;
}

/*
 * @routine 12DC:5AF SpawnWhileEarly12DC
 * WHAT IT DOES: In the first five animation steps, each eighth frame of its count, a kind $2E in the first free slot from $30 at its
 * place.
 * WAITS: no.
 */
static void spawn_while_early(unsigned slot, const Object *o)
{
    int to;

    if (o->anim_step >= 5)
        return;
    if ((lead_of(slot)->frames & 0x07u) != 0)
        return;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    object_start_at_place(KIND_SCATTER, slot, (unsigned)to);
}

/*
 * @routine 12DC:569 SpitWhileList12DC
 * WHAT IT DOES: Substate 1. It steers and scatters while its list plays; the frame changing to $25 sounds $2E and starts a kind $2F in
 * slot $50 (cleared first) with its facing; at the list's end, state 2.
 * WAITS: no.
 */
static void moves_spit(unsigned slot, Object *o)
{
    FrameStep step;

    steer_and_bob(slot);
    spawn_while_early(slot, o);
    step = object_play_list(slot, stage12_lead_spit_list());
    if (step == FRAME_LIST_ENDED) {
        o->state = STATE_STALK;
        o->substate = 0;
        return;
    }
    if (step != FRAME_CHANGED || o->frame != 0x25)
        return;
    sound_play(0x2E);
    object_clear(SPIT_SLOT);
    object_start_at_place(KIND_SPIT, slot, SPIT_SLOT);
    g.objects[SPIT_SLOT].facing_left = o->facing_left;
}

/*
 * @routine 12DC:603 SpawnThreeAtStep12DC
 * WHAT IT DOES: At animation step 10, sound $25 and three kind $30 in the first free slots from $30 (it stops at one it does not find),
 * numbered 0 to 2 as their start argument, with its facing.
 * WAITS: no.
 */
static void spawn_three_at_step(unsigned slot, const Object *o)
{
    if (o->anim_step != 10)
        return;
    sound_play(0x25);
    for (unsigned n = 0; n < 3; n++) {
        int to = object_find_free(FREE_FIRST, FREE_END);
        Object *scatter;

        if (to < 0)
            return;
        object_start_at_place(KIND_THREE, slot, (unsigned)to);
        scatter = &g.objects[to];
        scatter->start_arg = (uint8_t)n;
        scatter->facing_left = o->facing_left;
    }
}

/*
 * @routine 12DC:5C8 BobSpawnWhileList12DC
 * WHAT IT DOES: Substate 2. It steers and starts the three while its list plays; at the list's end, state 2.
 * WAITS: no.
 */
static void moves_bob(unsigned slot, Object *o)
{
    steer_and_bob(slot);
    spawn_three_at_step(slot, o);
    if (object_play_list(slot, stage12_lead_bob_list()) != FRAME_LIST_ENDED)
        return;
    o->state = STATE_STALK;
    o->substate = 0;
}

/*
 * @routine 12DC:62F ThrowUp12DC
 * WHAT IT DOES: Substate 3. No X speed, a Y speed of $F900 (up 7), a count of $30 steps and on a substate.
 * WAITS: no.
 */
static void moves_throw_up(Object *o)
{
    o->vx = 0;
    o->vy = -0x0700;
    OBJECT_OWN(Stage12Lead, o)->steps = 0x30;
    o->substate++;
}

/*
 * @routine 12DC:648 SpinCount12DC
 * WHAT IT DOES: Substate 4. Its angle goes on by 6; the steps count down, and at zero they are $1C and it is on a substate.
 * WAITS: no.
 */
static void moves_spin(Object *o)
{
    Stage12Lead *l = OBJECT_OWN(Stage12Lead, o);

    l->angle = (uint8_t)(l->angle + 6u);
    if (--l->steps != 0)
        return;
    l->steps = 0x1C;
    o->substate++;
}

/*
 * @routine 12DC:670 AimTrailThenSteer12DC
 * WHAT IT DOES: While its steps run, its angle turns 8 toward $40 (a quarter turn up) in multiples of 8, and on the last step it sounds
 * $1A and takes the angle from the slot after it to the player (16 above his Y) in multiples of 8, its mode 1. With no steps left its
 * mode is 0 and the whole trail holds its angle.
 * WAITS: no.
 */
static void aim_trail_then_steer(unsigned slot)
{
    Stage12Lead *l = lead_of(slot);
    const Object *next = &g.objects[slot + 1u];
    const Object *player = &g.objects[PLAYER_SLOT];

    if (l->steps == 0) {
        l->mode = 0;
        memset(trail, l->angle, sizeof trail);
        return;
    }
    if (--l->steps != 0) {
        l->angle = (uint8_t)(turn_angle_toward(l->angle, 0x40, STEER_RATE) & 0xF8u);
        return;
    }
    sound_play(0x1A);
    l->angle = (uint8_t)(angle_between_offset(object_px_x(next), object_px_y(next), object_px_x(player), object_px_y(player), 0x0000,
                                              -0x10) & 0xF8u);
    l->mode = 1;
}

/*
 * @routine 12DC:65F AimThenFallToState2_12DC
 * WHAT IT DOES: Substate 5. It aims (AimTrailThenSteer12DC) and falls; on landing, state 2.
 * WAITS: no.
 */
static void moves_aim_fall(unsigned slot, Object *o)
{
    aim_trail_then_steer(slot);
    if (!fall_to_floor(slot))
        return;
    o->state = STATE_STALK;
    o->substate = 0;
}

/*
 * @routine 12DC:6C2 LaunchUpByFacing12DC
 * WHAT IT DOES: Substate 6. Both bytes of its X speed are the table's byte for its facing, its Y speed is $F8C0 and on a substate.
 * WAITS: no.
 */
static void moves_launch(Object *o)
{
    o->vx = stage12_lead_launch(o->facing_left);
    o->vy = -0x0740;
    o->substate++;
}

/*
 * @routine 12DC:6E5 BobFallThenState2_12DC
 * WHAT IT DOES: Substate 7. It steers and falls; on landing, state 2.
 * WAITS: no.
 */
static void moves_bob_fall(unsigned slot, Object *o)
{
    steer_and_bob(slot);
    if (!fall_to_floor(slot))
        return;
    o->state = STATE_STALK;
    o->substate = 0;
}

/*
 * @routine 12DC:526 JumpByPhaseTable12DC526
 * WHAT IT DOES: State 4: the move for its substate, 0 to 7 (the table at $BD38).
 * WAITS: no.
 */
static void lead_moves(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0: moves_next(slot, o); break;
    case 1: moves_spit(slot, o); break;
    case 2: moves_bob(slot, o); break;
    case 3: moves_throw_up(o); break;
    case 4: moves_spin(o); break;
    case 5: moves_aim_fall(slot, o); break;
    case 6: moves_launch(o); break;
    case 7: moves_bob_fall(slot, o); break;
    default: stage12_stop_unhandled("stage12 lead moves (JumpByPhaseTable12DC526)", "substate", o->substate, 7);
    }
}

/* ---- state 5: the charge ---- */

#define CHARGE_INVULN 0x08u
#define CHARGE_SPIN 4u
#define CHARGES_BEFORE_TURN 3u
#define CHARGE_AFTER_COUNT 0x20u
#define CHARGE_AFTER_SUBSTATE 6u

/*
 * @routine 12DC:6F6 ChargeCountHits12DC
 * WHAT IT DOES: State 5. While its list plays it moves along X at the table's speed for its facing, turning at a wall, and its angle goes
 * on by 4. At the list's end it is safe for 8 frames, its count is halved, its charges count on and it is in state 2; on the third charge
 * it is in state 4 at substate 6 instead, with a count of $20 and no charges.
 * WAITS: no.
 */
static void lead_charge(unsigned slot, Object *o)
{
    Stage12Lead *l = lead_of(slot);

    if (object_play_list(slot, stage12_lead_charge_list()) != FRAME_LIST_ENDED) {
        o->vx = stage12_lead_charge_speed(o->facing_left);
        move_bounce_off_wall(slot);
        l->angle = (uint8_t)(l->angle + CHARGE_SPIN);
        return;
    }
    o->invuln_timer = CHARGE_INVULN;
    l->count = (uint8_t)(l->count >> 1);
    l->hits++;
    o->state = STATE_STALK;
    if (l->hits < CHARGES_BEFORE_TURN)
        return;
    o->state = STATE_TURN;
    o->substate = CHARGE_AFTER_SUBSTATE;
    l->count = CHARGE_AFTER_COUNT;
    l->hits = 0;
}

/* ---- state 6: its death ---- */

#define DISSOLVE_STEP 0x13u
#define DISSOLVE_MASK 0x3Fu
#define DISSOLVE_PATTERNS 13u
#define DEATH_WAIT 0x40u
#define DEATH_SCRIPT_WAIT 0x80u
#define DEATH_SCRIPT_FIRST 0x8Bu
#define DEATH_SCRIPTS 4u
#define DEATH_SCRIPT_SLOT 5u

/*
 * @routine 12DC:790 FallListThenWait12DC
 * WHAT IT DOES: Substate 0. It falls to the floor and its list plays; at the list's end its steps are $40 and on a substate.
 * WAITS: no.
 */
static void dead_fall(unsigned slot, Object *o)
{
    (void)fall_to_floor(slot);
    if (object_play_list(slot, stage12_lead_fall_list()) == FRAME_LIST_ENDED) {
        lead_of(slot)->steps = DEATH_WAIT;
        o->substate++;
    }
}

/*
 * @routine 12DC:7B6 ScriptsAtCounts12DC
 * WHAT IT DOES: Substate 1. Its steps count down; at zero they are $80 and on a substate; on the table's four counts script $8B plus
 * that count's place starts in slot 5.
 * WAITS: no.
 */
static void dead_scripts(unsigned slot, Object *o)
{
    Stage12Lead *l = lead_of(slot);

    if (--l->steps == 0) {
        l->steps = DEATH_SCRIPT_WAIT;
        o->substate++;
        return;
    }
    for (unsigned n = 0; n < DEATH_SCRIPTS; n++) {
        if (l->steps == stage12_lead_script_count(n)) {
            script_slot_start(DEATH_SCRIPT_SLOT, 1, (uint8_t)(DEATH_SCRIPT_FIRST + n));
            return;
        }
    }
    (void)slot;
}

/*
 * @routine 12DC:7EF DissolveStepWorkO12DC
 * WHAT IT DOES: On every other frame of its count its dissolve's step goes on by $13 (to $3F) and that step is applied to 13 patterns.
 * WAITS: no.
 */
static void dissolve_step(unsigned slot)
{
    Stage12Lead *l = lead_of(slot);

    if ((l->frames & 0x01u) != 0)
        return;
    l->dissolve = (uint8_t)((l->dissolve + DISSOLVE_STEP) & DISSOLVE_MASK);
    stage12_dissolve_step(stage12_lead_pattern_word, 0, DISSOLVE_PATTERNS, l->dissolve);
}

/*
 * @routine 12DC:7E3 DissolveThenClear12DC
 * WHAT IT DOES: Substate 2. A dissolve step; its steps count down and at zero it goes.
 * WAITS: no.
 */
static void dead_dissolve(unsigned slot)
{
    dissolve_step(slot);
    if (--lead_of(slot)->steps == 0)
        object_clear(slot);
}

/*
 * @routine 12DC:759 TurnThenSubstate12DC
 * WHAT IT DOES: State 6. Its angle turns 8 toward the angle its facing names, in multiples of 8; its bob is 0; then the handler of its
 * substate: 0 falls, 1 starts the scripts, 2 dissolves.
 * WAITS: no.
 */
static void lead_dead(unsigned slot, Object *o)
{
    Stage12Lead *l = lead_of(slot);

    l->angle = (uint8_t)(turn_angle_toward(l->angle, stage12_lead_facing_angle(o->facing_left), STEER_RATE) & 0xF8u);
    l->bob = 0;
    switch (o->substate) {
    case 0: dead_fall(slot, o); break;
    case 1: dead_scripts(slot, o); break;
    case 2: dead_dissolve(slot); break;
    default: stage12_stop_unhandled("stage12 lead dead (TurnThenSubstate12DC)", "substate", o->substate, 2);
    }
}

/* ---- the frame's ends ---- */

#define PARRY_HIT 5u
#define PARRY_SOUND 0x78u
#define HIT_DEAD 0x80u

/*
 * @routine 12DC:331 ParryWhenHit12DC
 * WHAT IT DOES: In states 2 and 3, a hit of 5 or more: sound $78, it faces the player's side, state 5 and its animation starts over.
 * WAITS: no.
 */
static void parry_when_hit(unsigned slot, Object *o)
{
    if (o->hit_taken < PARRY_HIT)
        return;
    if (o->state != STATE_STALK && o->state != STATE_RETREAT)
        return;
    sound_play(PARRY_SOUND);
    o->facing_left = object_left_of_player(slot);
    o->state = STATE_CHARGE;
    restart_animation(o);
}

/*
 * @routine 12DC:35C HitStopToState6_12DC
 * WHAT IT DOES: Under state 6, once hit: no hit box, no speed, its animation starts over, state 6 and substate 0.
 * WAITS: no.
 */
static void hit_stop_to_dead(Object *o)
{
    if (o->state >= STATE_DEAD || (o->hit_status & HIT_DEAD) == 0)
        return;
    o->hitbox_on = 0;
    o->vx = 0;
    o->vy = 0;
    restart_animation(o);
    o->state = STATE_DEAD;
    o->substate = 0;
}

/*
 * @routine 12DC:388 JumpByStateTable12DC388
 * WHAT IT DOES: The lead's handler for its state, 0 to 6 (the table at $BB9A).
 * WAITS: no.
 */
static void lead_states(unsigned slot, Object *o)
{
    switch (o->state) {
    case STATE_LOAD: lead_load(slot, o); break;
    case STATE_LAND: lead_land(slot, o); break;
    case STATE_STALK: lead_stalk(slot, o); break;
    case STATE_RETREAT: lead_retreat(slot, o); break;
    case STATE_TURN: lead_moves(slot, o); break;
    case STATE_CHARGE: lead_charge(slot, o); break;
    case STATE_DEAD: lead_dead(slot, o); break;
    default: stage12_stop_unhandled("stage12 lead states (JumpByStateTable12DC388)", "state", o->state, 6);
    }
}

/*
 * @routine 12DC:21F LeadTrail12DC
 * WHAT IT DOES: Kind $2C. It counts its frames; a hit of 5 or more in states 2 and 3 parries; a hit that kills it stops it for state 6;
 * then the handler of its state; then the trail moves along one and takes the whole part of its bob plus its angle at its head.
 * WAITS: no.
 */
void stage12_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Lead *l = lead_of(slot);

    l->frames++;
    parry_when_hit(slot, o);
    hit_stop_to_dead(o);
    lead_states(slot, o);
    memmove(&trail[1], &trail[0], sizeof trail - 1u);
    trail[0] = (uint8_t)((uint8_t)step_whole((int16_t)l->bob) + l->angle);
}

/* ---- kind $2D: the streamers ---- */

#define STREAMER_ENTRIES (STREAMERS * 4u)
#define STREAMER_FIRST_SPEED 0x0800u
#define STREAMER_TURN_RATE 8u
#define STREAMER_TURN_MASK 0xF8u
#define STREAMER_FOLLOW_TOP 0x0800u     /* its speed settles at this while it follows the trail */
#define STREAMER_TURN_TOP 0x0E00u       /* and at this while it turns toward the lead's angle */
#define STREAMER_FOLLOW_STEP (-0x0100)  /* 1 pixel a frame less */
#define STREAMER_TURN_STEP 0x0200       /* 2 pixels a frame more */
#define STREAMER_TURN_FRAMES 0x18u

/*
 * @routine 12DD:059 LoadFrameByWorkD12DD
 * WHAT IT DOES: State 0. Its record, the frame the table gives for its number and a speed of 8.
 * WAITS: no.
 */
static void streamer_load(unsigned slot, Object *o)
{
    Stage12Streamer *s = streamer_of(slot);

    (void)object_load_record(slot);
    o->frame = stage12_streamer_frame(s->index);
    s->speed = STREAMER_FIRST_SPEED;
}

/*
 * @routine 12DD:0B3 FollowSlot16Piece12DD_0B3
 * @routine 12DD:14D FollowSlot16Piece12DD_14D
 * WHAT IT DOES: It takes the lead's attribute and hit-test, the place of the slot before it, and then moves by the whole speeds the table
 * gives for its number and the lead's facing (the X from the state's table, the Y two bytes on).
 * WAITS: no.
 */
static void streamer_follow(unsigned slot, Object *o, unsigned table)
{
    const Object *lead = &g.objects[LEAD_SLOT];
    unsigned index = streamer_of(slot)->index * 4u + lead->facing_left;

    /* the tables hold four entries a streamer, eight streamers: 32 (the streamer's number is 0 to 7 and the facing 0 or 1) */
    if (index >= STREAMER_ENTRIES) {
        fprintf(stderr, "rondo: stage12_lead.c streamer_follow: entry %u is outside the %u entries of the streamer tables\n", index, STREAMER_ENTRIES);
        exit(1);
    }

    o->sprite_attr = lead->sprite_attr;
    o->hitbox_on = lead->hitbox_on;
    object_copy_place(slot - 1u, slot);
    object_set_vx_whole(o, stage12_streamer_offset_x(table, index));
    object_set_vy_whole(o, stage12_streamer_offset_y(table, index));
    object_apply_velocity(slot);
}

/*
 * @routine 12DD:0FF AddWhileNotAt12DD
 * WHAT IT DOES: Its speed takes `step` until it is `target`.
 * WAITS: no.
 */
static void streamer_settle(Stage12Streamer *s, uint16_t target, int step)
{
    if (s->speed != target)
        s->speed = (uint16_t)(s->speed + step);
}

/*
 * @routine 12DD:073 OrbitByTrail12DD
 * WHAT IT DOES: State 1. It follows (the first table); its angle is the trail's at its lag, and it flies at its speed along it; its speed
 * settles at 8 (it is 1 less a frame). Once the lead's mode is not 0 it has $18 frames to turn and is in state 2.
 * WAITS: no.
 */
static void streamer_orbit(unsigned slot, Object *o)
{
    Stage12Streamer *s = streamer_of(slot);
    unsigned lag;

    streamer_follow(slot, o, 0);
    lag = stage12_streamer_lag(s->index);
    if (lag >= TRAIL_BYTES) {
        fprintf(stderr, "rondo: stage12_lead.c streamer_orbit: lag %u is outside the trail of %u angles\n", (unsigned)lag, TRAIL_BYTES);
        exit(1);
    }
    s->angle = trail[lag];
    object_set_velocity_from_angle(o, s->angle, s->speed);
    object_apply_velocity(slot);
    streamer_settle(s, STREAMER_FOLLOW_TOP, STREAMER_FOLLOW_STEP);
    if (lead_of(LEAD_SLOT)->mode == 0)
        return;
    s->count = STREAMER_TURN_FRAMES;
    o->state++;
}

/*
 * @routine 12DD:110 OrbitTurn12DD
 * WHAT IT DOES: State 2. It follows (the second table); its angle turns 8 toward the lead's, in multiples of 8, and it flies at its speed
 * along it; its speed settles at $0E (2 more a frame). After $18 frames it is in state 1 again.
 * WAITS: no.
 */
static void streamer_turn(unsigned slot, Object *o)
{
    Stage12Streamer *s = streamer_of(slot);

    streamer_follow(slot, o, 1);
    s->angle = (uint8_t)(turn_angle_toward(s->angle, lead_of(LEAD_SLOT)->angle, STREAMER_TURN_RATE) & STREAMER_TURN_MASK);
    object_set_velocity_from_angle(o, s->angle, s->speed);
    object_apply_velocity(slot);
    streamer_settle(s, STREAMER_TURN_TOP, STREAMER_TURN_STEP);
    if (--s->count == 0)
        o->state--;
}

/*
 * @routine 12DD:037 StateWhileOwner12DD
 * WHAT IT DOES: Kind $2D. While slot $10 holds kind $2C, the handler of its state: 0 loads, 1 orbits, 2 turns; else it goes.
 * WAITS: no.
 */
void stage12_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[LEAD_SLOT].kind != LEAD_KIND) {
        object_clear(slot);
        return;
    }
    switch (o->state) {
    case 0: streamer_load(slot, o); break;
    case 1: streamer_orbit(slot, o); break;
    case 2: streamer_turn(slot, o); break;
    default: stage12_stop_unhandled("stage12_kind_2d (StateWhileOwner12DD)", "state", o->state, 2);
    }
}

/* ---- kind $2F: the spit ---- */

#define SPIT_START_VY (-0x1000)
#define SPIT_FRAME 0x36u

/*
 * @routine 12DD:1B1 LaunchAtListEnd12DD
 * WHAT IT DOES: State 1. Its list plays; at its end it takes a step of X by its facing and $F0 up (whole speeds, moved by), then flies at the
 * table's speed for its facing, hit-tested ($02), as frame $36, and is on a state.
 * WAITS: no.
 */
static void spit_launch(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage12_spit_list()) != FRAME_LIST_ENDED)
        return;
    o->vx = stage12_spit_step(o->facing_left);
    o->vy = SPIT_START_VY;
    object_apply_velocity(slot);
    o->vx = stage12_spit_speed(o->facing_left);
    o->hitbox_on = 2;
    o->frame = SPIT_FRAME;
    o->state++;
}

/*
 * @routine 12DD:1FB ListThenMove12DD_1FB
 * WHAT IT DOES: State 2. Its second list plays and it moves along X.
 * WAITS: no.
 */
static void spit_fly(unsigned slot)
{
    (void)object_play_list(slot, stage12_spit_fly_list());
    object_apply_velocity_x(slot);
}

/*
 * @routine 12DD:199 JumpByStateTable12DD199
 * WHAT IT DOES: Kind $2F. State 0 loads its record ($40D2), 1 waits out its list and launches, 2 flies.
 * WAITS: no.
 */
void stage12_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: (void)object_load_record(slot); break;
    case 1: spit_launch(slot, o); break;
    case 2: spit_fly(slot); break;
    default: stage12_stop_unhandled("stage12_kind_2f (JumpByStateTable12DD199)", "state", o->state, 2);
    }
}
