/*
 * stage5_d.c: zStage 5's kinds $39 (the piece that hops and falls), $3B (the thrown dagger), $3C (the walker that waits and then
 * summons) and $41 (the shield that follows its holder), and the states of kind $38, the rider carrier (the record's
 * stage05_objects_d.c, sector 093F, runs D083 to D81B).
 *
 * The kinds' own bytes are named below (the carrier's, kind $38, and the walker's, kind $3C, share the wait count).
 */
#include "audio/audio.h"
#include "data/stage5_d_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage5.h"
#include "object/stage5_d.h"
#include "system/channels.h"
#include "video/video.h"

/* Kind $38's own state (kind $3C uses its count alone). */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* kinds $38 and $3C: frames of a wait or count down */
    uint8_t pause;                      /* frames of its pause between attacks */
    uint8_t walk_direction;             /* 0 walking left, 1 walking right */
    uint8_t attacks_made;               /* attacks made (its low two bits pick the next pause) */
    uint8_t attack_order_index;         /* the count the next attack is picked by */
    uint8_t unused[OWN_3720 - OWN_3670];
    uint8_t throws_left;                /* repeats of a throw left */
    uint8_t dissolve_step;              /* the dissolve's step */
} Stage5Witch;
OBJECT_OWN_FITS(Stage5Witch);
#define COUNT(o) (OBJECT_OWN(Stage5Witch, o)->count)
#define PAUSE(o) (OBJECT_OWN(Stage5Witch, o)->pause)
#define WALK_DIRECTION(o) (OBJECT_OWN(Stage5Witch, o)->walk_direction)
#define ATTACKS_MADE(o) (OBJECT_OWN(Stage5Witch, o)->attacks_made)
#define THROWS_LEFT(o) (OBJECT_OWN(Stage5Witch, o)->throws_left)
#define DISSOLVE_STEP(o) (OBJECT_OWN(Stage5Witch, o)->dissolve_step)
#define ATTACK_ORDER_INDEX(o) (OBJECT_OWN(Stage5Witch, o)->attack_order_index)
#define PAGE 0x100u                             /* a pixel position of this or more is off the first screen */

enum {
    KIND_RIDER_BELOW = 0x39,            /* started under the carrier */
    KIND_RIDER_ABOVE = 0x41,            /* and above it */
    KIND_CARRIER = 0x38,                /* what the shield follows */
    KIND_THROWN = 0x3B,                 /* what the carrier throws */
    KIND_DROP = 0x9E,                   /* what rains */
    KIND_BURST = 0x93,                  /* what the carrier becomes when it has dissolved */
};

enum {
    SLOT_BELOW = 1,                     /* the riders' slots, one under and one over the carrier's */
    SLOT_ABOVE = 1,
    SLOT_FIRST_THROWN = 0x30,           /* the slots a thrown object or a drop may take: $30 to $3F */
    SLOT_END_THROWN = 0x40,
};

enum {
    LIST_CHANNEL_RIDERS = 5,            /* the channel and the list the carrier's start sets running */
    LIST_RIDERS = 0x84,
    LIST_KIND = 2,
    RIDERS_PAUSE = 0x50,                /* frames before the carrier first attacks */
};

enum {
    STATE_HOP_LOADED = 0,               /* kind $39 */
    STATE_HOP_IDLE = 1,
    STATE_HOP = 2,
    STATE_DAGGER_START = 0,             /* kind $3B: any other state is the flight */
    STATE_WALKER_START = 0,             /* kind $3C */
    STATE_WALKER_LEFT = 1,
    STATE_WALKER_PAUSE = 2,
    STATE_WALKER_SUMMON = 3,
    STATE_CARRIER_RIGHT_END = 2,        /* kind $38's states these routines move it between */
    STATE_CARRIER_LEFT_END = 3,
    STATE_CARRIER_ATTACK = 4,
    STATE_CARRIER_AFTER_ATTACK = 3,
    STATE_BURST_START = 0,
    STATE_ATTACK_START = 0,
};

enum {
    ATTACK_PICK = 0,                    /* the substates of the attack state */
    ATTACK_SLASH = 1,
    ATTACK_BACKSTEP = 2,
    ATTACK_THRUST = 3,
    ATTACK_THROW = 4,
    ATTACK_END = 5,
    ATTACK_COUNT_MASK = 0x07,           /* the attack count's bits the order table is read by */
    PAUSE_COUNT_MASK = 0x03,            /* and the pause table */
    REPEAT_MASK = 0x03,                 /* a throw repeats up to three times more */
    THROW_REPEAT_STEP = 6,              /* the step of the throw's list a repeat starts from */
    THROW_FRAME = 0x24,                 /* the frame the dagger leaves the hand at */
    SLASH_SOUND_STEP = 8,               /* the step of each list a sound comes on */
    THRUST_SOUND_STEP = 9,
    ATTACK_WAIT = 0x40,                 /* frames the back step waits after a slash or thrust */
    ROAR_WAIT = 0x40,
    RAIN_WAIT = 0x80,
};

enum {
    SOUND_SLASH_A = 0x95,
    SOUND_SLASH_B = 0x1A,
    SOUND_THRUST_B = 0x07,
    SOUND_THROW_A = 0x1B,
    SOUND_THROW_B = 0x96,
    SOUND_DROP = 0x18,
    SOUND_ROAR = 0x97,
};

enum {
    PROBE_HEIGHT_WALK = 8,              /* the carrier's probes */
    PROBE_HEIGHT_WALKER = 0x0A,         /* the walker's */
    RAIN_ROWS = 8,
    DISSOLVE_STEP_ADD = 0x13,           /* the strips' dissolve step advances by this, in 64 */
    DISSOLVE_STEP_MASK = 0x3F,
    DISSOLVE_LINE_SHIFT = 4,            /* the step's high bits pick which of four words of each four are masked */
    DISSOLVE_BIT_MASK = 0x0F,           /* and its low bits which bit of each word goes */
    DISSOLVE_LINE_MASK = 0x03,
    DISSOLVE_WORDS = 0x40,              /* the words of a strip */
    BURST_SPEED_UP = 5 * 0x100,         /* the burst rises at 5 pixels a frame (8.8) */
    BURST_INVULNERABLE = 0x16,
    DAGGER_THROW_SPEED_Y = 0x1B,
    DAGGER_FIRST_FRAME = 0x2B,
    HOLD_FRAME_A = 0x86,                /* the frames of the walker's list it does not move on */
    HOLD_FRAME_B = 0x87,
    SHIELD_ROWS_LAST = 0x22,            /* the shield's box rows: one for each holder frame from 1 to $23 */
    HOP_SPEED_Y = 0xFE,                 /* the hop rises at 2 pixels a frame */
    LOOP_FLAG_HELD = 0x02,
    WALK_LEFT_SPEED = 0xFE,             /* the walker's X speed once landed: 2 to the left */
    NO_WAIT = 0xFF,                     /* a walker with this wait stays for good */
    MAP_LEFT_END = 0x0720,              /* the carrier turns round at these map X positions */
    MAP_RIGHT_END = 0x07A0,
};

enum { PROBE_REQUEST_FLOOR_LIFT = PROBE_FLOOR | PROBE_FLOOR_PUSH };

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* The object's X on the map: the camera's plus its own, a word. */
static unsigned map_x(const Object *o)
{
    /* one 16-bit sum: the carry from the pixel byte into the screen byte is the word add's own */
    return (uint16_t)(object_px_x(o) + scroll_level_x(0));
}

/* ---- the carrier's walk ---- */

/*
 * @routine 093F:0F3 MoveTurningAtWalls093F
 * WHAT IT DOES: Moves along X. With no floor ahead or a wall ahead, turns back and moves again.
 * WAITS: no.
 */
static void move_turning_at_walls(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned ahead;

    object_apply_velocity_x(slot);
    (void)object_probe_terrain(PROBE_REQUEST_FLOOR_LIFT, slot, PROBE_HEIGHT_WALK, PROBE_LOOK_PLAIN);
    ahead = (unsigned)(o->vx >= 0);                     /* 0 going left, 1 going right */
    if (g.tile_hit[ahead + 1u] & 0x01u) {
        (void)object_probe_terrain(PROBE_WALL, slot, PROBE_HEIGHT_WALK, PROBE_LOOK_PLAIN);
        ahead = (unsigned)(o->vx >= 0) << 1;
        if (((g.tile_hit[ahead] | g.tile_hit[ahead + 1u]) & 0x02u) == 0)
            return;
    }
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
}

/*
 * @routine 093F:0DD StepAndPickSpeed093F
 * WHAT IT DOES: Steps the walking list; on a new frame takes the X speed for the walk's direction and moves, turning at walls.
 * WAITS: no.
 */
static void step_and_pick_speed(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage5_d_walk_list()) != FRAME_CHANGED)
        return;
    o->vx = stage5_d_walk_speed(WALK_DIRECTION(o));       /* every write of this kind's X speed is a whole part (and its negates keep that): the fraction is 0 */
    move_turning_at_walls(slot);
}

/*
 * @routine 093F:144 CountPauseThenState4_093F
 * WHAT IT DOES: Counts the pause out and then goes to the attack state.
 * WAITS: no.
 */
static void count_pause_then_attack(Object *o)
{
    if (PAUSE(o) != 0) {
        PAUSE(o)--;
        return;
    }
    o->state = STATE_CARRIER_ATTACK;
    o->substate = STATE_ATTACK_START;
}

/*
 * @routine 093F:083 SetUpRidersAround093F
 * WHAT IT DOES: Loads the record, starts list channel 5 with list $84, a pause of $50, and a rider of kind $39 in the slot below
 * and one of kind $41 in the slot above.
 * WAITS: no.
 */
void stage5_set_up_riders_around(unsigned slot)
{
    unsigned below = slot - SLOT_BELOW;
    unsigned above = slot + SLOT_ABOVE;

    (void)object_load_record(slot);
    list_channel_start(LIST_CHANNEL_RIDERS, LIST_KIND, LIST_RIDERS);
    PAUSE(&g.objects[slot]) = RIDERS_PAUSE;
    object_clear(below);
    object_start_at_place(KIND_RIDER_BELOW, slot, below);
    object_clear(above);
    object_start_at_place(KIND_RIDER_ABOVE, slot, above);
}

/*
 * @routine 093F:0AA NextOnFirstScreen093F
 * WHAT IT DOES: Goes on a state once it is on the first screen.
 * WAITS: no.
 */
void stage5_next_on_first_screen(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_px_x(o) < PAGE)
        o->state++;
}

/*
 * @routine 093F:0B3 WalkLeftUntilMap720_093F
 * WHAT IT DOES: Walks left; left of its end on the map, goes to the state of walking the other way. Counts the pause down.
 * WAITS: no.
 */
void stage5_walk_left_until_map_x(unsigned slot)
{
    Object *o = &g.objects[slot];

    step_and_pick_speed(slot);
    WALK_DIRECTION(o) = 0;
    if (map_x(o) < MAP_LEFT_END)
        o->state = STATE_CARRIER_LEFT_END;
    count_pause_then_attack(o);
}

/*
 * @routine 093F:156 WalkRightUntilMap8A0_093F
 * WHAT IT DOES: Walks right; at its right end on the map, goes to the state of walking left. Counts the pause down.
 * WAITS: no.
 */
void stage5_walk_right_until_map_x(unsigned slot)
{
    Object *o = &g.objects[slot];

    step_and_pick_speed(slot);
    WALK_DIRECTION(o) = 1;
    if (map_x(o) >= MAP_RIGHT_END)
        o->state = STATE_CARRIER_RIGHT_END;
    count_pause_then_attack(o);
}

/* ---- the attacks ---- */

/*
 * @routine 093F:325 EndAttack093F
 * WHAT IT DOES: Goes back to the walking state with its animation restarted, the next pause from the table by the attacks made.
 * WAITS: no.
 */
static void end_attack(Object *o)
{
    restart_animation(o);
    o->state = STATE_CARRIER_AFTER_ATTACK;
    ATTACKS_MADE(o)++;
    PAUSE(o) = stage5_d_attack_pause(ATTACKS_MADE(o) & PAUSE_COUNT_MASK);
}

/*
 * @routine 093F:1A2 PickNextAttack093F
 * WHAT IT DOES: Restarts the animation, takes a random repeat count and goes to the next attack from the table by attacks made.
 * WAITS: no.
 */
static void pick_next_attack(unsigned slot)
{
    Object *o = &g.objects[slot];

    restart_animation(o);
    THROWS_LEFT(o) = (uint8_t)(next_random(&g.random) & REPEAT_MASK);
    o->substate = stage5_d_next_attack(ATTACK_ORDER_INDEX(o) & ATTACK_COUNT_MASK);
    ATTACK_ORDER_INDEX(o)++;
}

/*
 * @routine 093F:1C8 SlashForward093F
 * WHAT IT DOES: Steps the slash's list, at its sound step sounding and moving forward, turning at walls; at its end a wait and
 * the next attack.
 * WAITS: no.
 */
static void slash_forward(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, stage5_d_slash_list());

    if (step == FRAME_LIST_ENDED) {
        COUNT(o) = ATTACK_WAIT;
        o->substate++;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    if (o->anim_step == SLASH_SOUND_STEP) {
        sound_play(SOUND_SLASH_A);
        sound_play(SOUND_SLASH_B);
    }
    o->vx = stage5_d_slash_speed(o->facing_left);       /* the fraction is 0, as in step_and_pick_speed */
    move_turning_at_walls(slot);
}

/*
 * @routine 093F:21B BackStepWaiting093F
 * WHAT IT DOES: Steps the back step's list, backing away on each new frame; when the wait is over, ends the attack.
 * WAITS: no.
 */
static void back_step_waiting(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage5_d_backstep_list()) == FRAME_CHANGED) {
        o->vx = stage5_d_backstep_speed(o->facing_left);       /* the fraction is 0, as in step_and_pick_speed */
        move_turning_at_walls(slot);
    }
    if (--COUNT(o) != 0)
        return;
    end_attack(o);
}

/*
 * @routine 093F:24C ThrustForward093F
 * WHAT IT DOES: As the slash with the thrust's list and sounds; at its end a wait and the back step.
 * WAITS: no.
 */
static void thrust_forward(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, stage5_d_thrust_list());

    if (step == FRAME_LIST_ENDED) {
        COUNT(o) = ATTACK_WAIT;
        o->substate = ATTACK_BACKSTEP;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    if (o->anim_step == THRUST_SOUND_STEP) {
        sound_play(SOUND_SLASH_A);
        sound_play(SOUND_THRUST_B);
    }
    o->vx = stage5_d_thrust_speed(o->facing_left);       /* the fraction is 0, as in step_and_pick_speed */
    move_turning_at_walls(slot);
}

/*
 * @routine 093F:2C8 ThrowRepeatedly093F
 * WHAT IT DOES: Steps the throw's list, throwing an object of kind $3B with two sounds at its frame; at its end repeats from a
 * later step while repeats are left, then ends the attack.
 * WAITS: no.
 */
static void throw_repeatedly(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, stage5_d_throw_list());
    int thrown;

    if (step == FRAME_LIST_ENDED) {
        if (THROWS_LEFT(o) == 0) {
            end_attack(o);
            return;
        }
        THROWS_LEFT(o)--;
        o->anim_step = THROW_REPEAT_STEP;
        return;
    }
    if (step != FRAME_CHANGED || o->frame != THROW_FRAME)
        return;
    sound_play(SOUND_THROW_A);
    sound_play(SOUND_THROW_B);
    thrown = object_find_free(SLOT_FIRST_THROWN, SLOT_END_THROWN);
    if (thrown < 0)
        return;
    object_start_at_place(KIND_THROWN, slot, (unsigned)thrown);
    g.objects[thrown].facing_left = o->facing_left;
}

/*
 * @routine 093F:184 BySubstate093FD184
 * WHAT IT DOES: Goes to the attack substate's handler: 0 picks the next attack, 1 slashes, 2 backs away, 3 thrusts, 4 throws,
 * 5 ends the attack.
 * WAITS: no.
 */
void stage5_by_substate_attack(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case ATTACK_PICK: pick_next_attack(slot); break;
    case ATTACK_SLASH: slash_forward(slot); break;
    case ATTACK_BACKSTEP: back_step_waiting(slot); break;
    case ATTACK_THRUST: thrust_forward(slot); break;
    case ATTACK_THROW: throw_repeatedly(slot); break;
    case ATTACK_END: end_attack(&g.objects[slot]); break;
    default: break;                             /* the table has six handlers: a later substate is never set */
    }
}

/* ---- the rain and the dissolve ---- */

/*
 * @routine 093F:35C RoarThenWait093F
 * WHAT IT DOES: The roar's sound, a wait, and the next substate.
 * WAITS: no.
 */
static void roar_then_wait(Object *o)
{
    sound_play(SOUND_ROAR);
    COUNT(o) = ROAR_WAIT;
    o->substate++;
}

/*
 * @routine 093F:391 RainAtCounts093F
 * WHAT IT DOES: At one of eight counts starts a drop of kind $9E with a sound and the row's speeds, and moves it once.
 * WAITS: no.
 */
static void rain_at_counts(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned row;
    int drop;

    for (row = 0; row < RAIN_ROWS; row++)
        if (COUNT(o) == stage5_d_rain_count((uint8_t)row))
            break;
    if (row == RAIN_ROWS)
        return;
    drop = object_find_free(SLOT_FIRST_THROWN, SLOT_END_THROWN);
    if (drop < 0)
        return;
    object_start_at_place(KIND_DROP, slot, (unsigned)drop);
    sound_play(SOUND_DROP);
    g.objects[drop].vx = stage5_d_rain_speed((uint8_t)row, 0);       /* find_free emptied the slot: the fractions are 0 */
    g.objects[drop].vy = stage5_d_rain_speed((uint8_t)row, 1);
    object_apply_velocity((unsigned)drop);
}

/*
 * @routine 093F:36A RainDown093F
 * WHAT IT DOES: Steps the rain's list, counting down and raining; at its end the next substate with a wait.
 * WAITS: no.
 */
static void rain_down(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage5_d_rain_list()) == FRAME_LIST_ENDED) {
        o->substate++;
        COUNT(o) = RAIN_WAIT;
        return;
    }
    COUNT(o)--;
    rain_at_counts(slot);
}

/*
 * @routine 093F:41A DissolveStrips093F, 093F:429 MakeDissolveMask093F, 093F:454 DissolveStripX093F, 093F:479 DissolveWords093F
 * WHAT IT DOES: Takes one bit off of every word of the ten tile strips whose place in four is the step's high bits, the bit the
 * step's low bits name: the picture of the carrier breaks up.
 * WAITS: no.
 */
static void dissolve_strips(uint8_t step)
{
    unsigned line = (unsigned)(step >> DISSOLVE_LINE_SHIFT);
    uint16_t mask = (uint16_t)~(1u << (step & DISSOLVE_BIT_MASK));

    for (unsigned strip = 0; strip < STAGE5_D_STRIPS; strip++) {
        TileWord place = stage5_d_strip_place(strip);

        for (unsigned index = 0; index < DISSOLVE_WORDS; index++) {
            uint16_t word;

            if ((index & DISSOLVE_LINE_MASK) != line)
                continue;
            word = (uint16_t)(tile_word(place.tile, place.word + index) & mask);
            tile_words_put(place.tile, place.word + index, &word, 1);
        }
    }
}

/*
 * @routine 093F:3E3 DissolveThenBurst093F
 * WHAT IT DOES: Every other count dissolves tiles by the step it advances; at the count's end becomes a burst (kind $93) rising.
 * WAITS: no.
 */
static void dissolve_then_burst(Object *o)
{
    if (--COUNT(o) == 0) {
        o->kind = KIND_BURST;
        o->state = STATE_BURST_START;
        o->vx = 0;
        o->vy = -BURST_SPEED_UP;
        o->invuln_timer = BURST_INVULNERABLE;
        return;
    }
    if (COUNT(o) & 0x01u)
        return;
    DISSOLVE_STEP(o) = (uint8_t)((DISSOLVE_STEP(o) + DISSOLVE_STEP_ADD) & DISSOLVE_STEP_MASK);
    dissolve_strips(DISSOLVE_STEP(o));
}

/*
 * @routine 093F:344 BySubstate093FD344
 * WHAT IT DOES: Goes to the substate's handler: 0 roars and waits, 1 rains, 2 dissolves and bursts.
 * WAITS: no.
 */
void stage5_by_substate_rain(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->substate) {
    case 0: roar_then_wait(o); break;
    case 1: rain_down(slot); break;
    case 2: dissolve_then_burst(o); break;
    default: break;                             /* the table has three handlers: a later substate is never set */
    }
}

/* ---- kind $3B: the thrown dagger ---- */

/*
 * @routine 093F:4DF FlyDagger093F
 * WHAT IT DOES: Steps the flight's list and takes the hit box the frame names; cleared at the list's end.
 * WAITS: no.
 */
static void fly_dagger(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t row;

    if (object_play_list(slot, stage5_d_dagger_list()) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    row = (uint8_t)(o->frame - DAGGER_FIRST_FRAME);
    o->hitbox_dx = stage5_d_dagger_box(row, 0);
    o->hitbox_dy = stage5_d_dagger_box(row, 1);
    o->hitbox_half_w = stage5_d_dagger_box(row, 2);
    o->hitbox_half_h = stage5_d_dagger_box(row, 3);
}

/*
 * @routine 093F:4C3 ThrownDagger093F
 * WHAT IT DOES: The first state loads it and moves it once, to where it is thrown from (the facing's offset across, a fixed
 * one down); every later state is its flight.
 * WAITS: no.
 */
void stage5_kind_3b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != STATE_DAGGER_START) {
        fly_dagger(slot);
        return;
    }
    (void)object_load_record(slot);
    o->vx = stage5_d_dagger_speed(o->facing_left);       /* a started slot: the fractions are 0 */
    o->vy = (int16_t)(DAGGER_THROW_SPEED_Y << 8);
    object_apply_velocity(slot);
}

/* ---- kind $39: the piece that hops and falls ---- */

/*
 * @routine 093F:569 FallStep093F
 * WHAT IT DOES: Falls without a speed limit and moves.
 * WAITS: no.
 */
static void fall_step(unsigned slot)
{
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 093F:53E HopFromFacing093F
 * WHAT IT DOES: Substate 0 hops, sideways by the facing and up at 2, leaving the held loop flag off; later substates fall.
 * WAITS: no.
 */
static void hop_from_facing(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->substate != 0) {
        fall_step(slot);
        return;
    }
    o->vx = (int16_t)stage5_d_hop_speed(o->facing_left);
    o->vy = (int16_t)(HOP_SPEED_Y << 8);       /* nothing wrote this kind's Y speed before its hop (gravity runs after it): the fraction is 0 */
    o->loop_flags = (uint8_t)(o->loop_flags & ~LOOP_FLAG_HELD);
    o->substate++;
}

/*
 * @routine 093F:526 ByState093FD526
 * WHAT IT DOES: Goes to the state's handler: 0 loads the record, 1 does nothing (the carrier moves it on), 2 hops and falls.
 * WAITS: no.
 */
void stage5_kind_39(unsigned slot)
{
    switch (g.objects[slot].state) {
    case STATE_HOP_LOADED: (void)object_load_record(slot); break;
    case STATE_HOP_IDLE: break;
    case STATE_HOP: hop_from_facing(slot); break;
    default: break;                             /* the table has three handlers: a later state is never set */
    }
}

/* ---- kind $3C: the walker ---- */

/*
 * @routine 093F:766 WaitByArgument093F
 * WHAT IT DOES: Sets the wait the start argument picks.
 * WAITS: no.
 */
static void wait_by_argument(Object *o)
{
    COUNT(o) = stage5_d_wait(o->start_arg);
}

/*
 * @routine 093F:75F LoadThenWaitByArgument093F
 * WHAT IT DOES: Loads the record and sets the wait.
 * WAITS: no.
 */
static void load_then_wait_by_argument(unsigned slot)
{
    (void)object_load_record(slot);
    wait_by_argument(&g.objects[slot]);
}

/*
 * @routine 093F:778 WalkLeftOnLanding093F
 * WHAT IT DOES: On landing goes on to the next state, walking left at 2 pixels a frame.
 * WAITS: no.
 */
static void walk_left_on_landing(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((object_stop_on_landing(slot, PROBE_HEIGHT_WALKER, true, false) & PROBE_FLOOR) == 0)
        return;
    o->state++;
    o->vx = (int16_t)(WALK_LEFT_SPEED << 8);       /* every write of this kind's X speed is a whole part (negated or not): the fraction is 0 */
}

/*
 * @routine 093F:810 TurnBack093F
 * WHAT IT DOES: Turns the speed and the facing about.
 * WAITS: no.
 */
static void turn_back(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_negate_velocity_x(slot);
    o->facing_left ^= 0x01u;
}

/*
 * @routine 093F:788 WalkAndPause093F
 * WHAT IT DOES: Steps the list the start argument picks and walks with the ground, turning at walls and, when the ground ends
 * under it, going back to the state of falling; the two frames $86 and $87 do not move it. When its wait is over, the wait is set
 * again and it goes on to the summoning state (a wait of $FF does not run out).
 * WAITS: no.
 */
static void walk_and_pause(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage5_d_walk_pause_list(o->start_arg)) == FRAME_CHANGED
        && o->frame != HOLD_FRAME_A && o->frame != HOLD_FRAME_B) {
        unsigned hits = object_move_and_land(slot, PROBE_HEIGHT_WALKER);

        if (hits & PROBE_WALL) {
            turn_back(slot);
            return;
        }
        if ((hits & PROBE_FLOOR) == 0) {
            o->vx = 0;       /* the fraction is 0, as above */
            o->state = STATE_WALKER_LEFT;
            return;
        }
    }
    if (COUNT(o) == NO_WAIT)
        return;
    if (--COUNT(o) != 0)
        return;
    wait_by_argument(o);
    o->state = STATE_WALKER_SUMMON;
    o->substate = 0;
}

/*
 * @routine 093F:745 ByState093FD745
 * WHAT IT DOES: Goes to the state's handler: 0 loads and sets its wait, 1 walks left on landing, 2 walks and pauses, 3 is the
 * summoner's substates (stage5_by_substate_summon).
 * WAITS: no.
 */
void stage5_kind_3c(unsigned slot)
{
    switch (g.objects[slot].state) {
    case STATE_WALKER_START: load_then_wait_by_argument(slot); break;
    case STATE_WALKER_LEFT: walk_left_on_landing(slot); break;
    case STATE_WALKER_PAUSE: walk_and_pause(slot); break;
    case STATE_WALKER_SUMMON: stage5_by_substate_summon(slot); break;
    default: break;                             /* the table has four handlers: a later state is never set */
    }
}

/* ---- kind $41: the shield ---- */

/*
 * @routine 093F:5B9 ShieldOnHolder093F
 * WHAT IT DOES: State 0 loads it. Then, while the slot below holds kind $38, takes its place, facing, hit box setting and the
 * hit box its frame names; else cleared.
 * WAITS: no.
 */
void stage5_kind_41(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *holder = &g.objects[slot - SLOT_BELOW];
    uint8_t row;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (holder->kind != KIND_CARRIER) {
        object_clear(slot);
        return;
    }
    object_copy_place(slot - SLOT_BELOW, slot);
    row = (uint8_t)(holder->frame - 1u);
    if (row >= SHIELD_ROWS_LAST)
        row = SHIELD_ROWS_LAST;
    o->hitbox_dx = stage5_d_shield_box(row, 0);
    o->hitbox_dy = stage5_d_shield_box(row, 1);
    o->hitbox_half_w = stage5_d_shield_box(row, 2);
    o->hitbox_half_h = stage5_d_shield_box(row, 3);
    o->facing_left = holder->facing_left;
    o->hitbox_on = holder->hitbox_on;
}
