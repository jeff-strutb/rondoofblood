/*
 * player_crashes.c: the objects of Richter's item crashes, the screen-filling attacks he makes when the crash button is pressed
 * with an item in hand: the stopwatch's (kind 6, and kind $10 aimed at enemies), the axe's chain (kind 8), the cross's burst
 * (kinds $0B and $0D, with the pieces of $0D's blade), the holy water's rain (kinds $0E and $0F), and the kinds $11 to $14.
 *
 * Each crash makes several objects: the first slot made does the setting up and makes the others. Each kind's frame runs its
 * state's handler; the states that several kinds share (the stopwatch's circling, the cross's flight) are written once.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "math/math.h"
#include "player/maria_objects.h"
#include "player/player_objects_internal.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "video/picture_places.h"

enum {
    FIRST_CRASH_SLOT = 4, LAST_CRASH_SLOT = 0x0F,
    SLOT_KIND6_LEAD = 5,                /* the slot the first of kind 6 and kind $10 is made in (the others fill 4 to 15) */
    SLOT_KIND8_LEAD = 5, SLOT_KIND13_LEAD = 5, SLOT_KIND20_LEAD = 5, SLOT_KIND20_HEAD = 6,

    /* kind 6, the stopwatch, and kind $10 */
    KIND6 = 6, KIND16 = 0x10, SOUND_KIND6 = 0x5F, KIND6_ANIMATION = 0x16, KIND6_ANIMATION_SPUN = 0x0E,
    KIND6_ANIMATION_END = 0x0F, KIND6_ANIMATION_FADE = 0x10, KIND6_SPIN_END = 0x73, CIRCLE_START_COUNT = 0x46,
    CIRCLE_SPEED = 0x04E0, CIRCLE_ANGLE_STEP = 2, KIND6_STATE_WAIT = 5, KIND6_STATE_FADE = 6,
    FADE_OUT = 2, KIND16_ATTRIBUTE = 0x85, KIND16_HIT_KIND = 0x0C, KIND16_AIM_FRAMES = 0x70, KIND16_AIM_SPEED = 0x0380,
    KIND16_TURN_AT = 0x38, TIME_SLOW_KIND16 = 2,

    /* kind 8, the chain */
    KIND_CHAIN = 8, KIND8_ANGLE = 0xA4, KIND8_HIT_KIND = 0x0A, KIND8_TAIL_ANIMATION = 6, KIND8_LEAD_ANIMATION = 0x19,
    KIND8_SOUND = 0x09, KIND8_START_DOWN = -24, KIND8_GROW = 0x18, KIND8_SPEED = 0x0100, KIND8_PATH_ENTRIES = 64,

    /* kinds $0B and $0D */
    KIND11_STEP = 2, KIND11_ANIMATION = 8, KIND11_SOUND_OTHER = 0x3D, KIND11_SOUND = 0x3E, KIND_ELEVEN_B = 0x0D, KIND_ELEVEN_C = 0x0C,
    KIND11_WOBBLE_FRAMES = 0x40, KIND11_HIT_KIND = 8, KIND11_START_DOWN = -8, KIND11_GROW = 0x70, KIND11_SPEED_TURN = 0x0F,
    KIND11_SCRIPT = 1, KIND11_SCRIPT_C = 3, SPEED_ONE_WHOLE = 0x0100,
    RAIN_DROPS = 10, SHOT_RISE = 16,
    KIND13_HIT_KIND = 0x0D, KIND13_ANIMATION_GROW = 0x17, KIND13_ANIMATION = 0x15, KIND13_FIRST_FRAME = 0x6E,
    KIND13_FIRST_PIECE = 6, KIND13_END_SLOT = 0x0F, KIND13_SPEED = 0x0160, KIND13_WOBBLE = 0x3C,
    PLAYER_STATE_REACH_A = 0x0B, PLAYER_STATE_REACH_B = 0x0C,

    /* kinds $0E and $0F */
    KIND14_STEP = 2, KIND14_SCRIPT = 2, KIND14_FRAMES = 0xA0, KIND14_SOUND = 0x33, KIND14_RASTER = 2,
    KIND14_FIRST_DROP = 6, KIND_DROP = 0x0F, DROP_FRAME = 0x61, DROP_HIT_KIND = 0x0B, DROP_SPEED_X = 4, DROP_SPEED_Y = 5,
    KIND_SHOT = 0x9C, SHOT_FIRST = 0x30, SHOT_END = 0x40,

    /* kinds $11 and $12 */
    KIND17_FRAME = 0x7A, KIND17_STEP_FIRST = 2, KIND17_STEP_LAST = 3,
    KIND18_STEP = 2, KIND18_AIM_X = 0x80, KIND18_AIM_Y = 0x50, KIND18_SPEED = 0x0400, KIND18_ANIMATION = 0x18,
    KIND18_BOX_LONG = 0x38, KIND18_BOX_SHORT = 0x18, KIND18_HIT_KIND = 0x0E, KIND18_HOLD = 0x10, KIND18_RISE = 0xFF,
    KIND18_FALL_AT = 0x80, KIND18_END_FRAMES = 0x24, KIND18_ROWS = 0x40, KIND18_POINTS = 0x0B,
    KIND18_SPEED_Y_ENTRY = 6, KIND18_FALL_BY = -16, KIND18_STEP_ACROSS = 0x40,

    /* kinds $13 and $14 */
    KIND19_STEP = 2, KIND19_FRAME = 0x12, KIND19_FIRST_LINK = 6, KIND19_LINK_END = 0x0E, KIND_LINK = 0x14,
    KIND19_STOPS = 8, KIND19_START_ACROSS = -14, KIND19_START_DOWN = -5, KIND19_SPEED_X = 5,
    KIND20_FRAME = 0x2C, KIND20_HEAD_FRAME = 0x12, KIND20_SOUND = 0x09, KIND20_HIT_KIND = 0x0A,
    KIND20_REACH_LIMIT = 0x6000, KIND20_WIDTH_LIMIT = 0x1800, KIND20_WIDTH_GROW = 0x40, KIND20_ANGLE_STEP = 4
};

/* ---- the crash objects' own state ---- */
typedef OBJECT_OWN_VIEW {
    union {
        uint8_t flight_angle;           /* kinds 6, 8, $0B, $0D and $10: the angle its velocity is set along */
        uint8_t rain_drop;              /* kind $0E, the rain: its next drop's slot less 6, 0 to 9 */
        uint8_t pair_rows_left;         /* kind $12, the pair that crosses the screen: rows of points left to clear */
    };
    union {
        uint8_t rain_place;             /* kind $0E: its next drop's place in the table, 0 to 15 */
        uint8_t pair_progress;          /* kind $12: the progress the stage's rows keep */
    };
    uint16_t flight_speed;              /* the fliers: the speed (8.8) along the angle */
    uint8_t unused_4[4];
    uint8_t link_stop;                  /* kind $13: 1 once a link was struck (the links set it on slot 5) */
    uint8_t link_stops_done;            /* kind $13: the stops taken */
} CrashOwn;
OBJECT_OWN_FITS(CrashOwn);
OBJECT_OWN_PLACE(CrashOwn, flight_speed, 2);
OBJECT_OWN_PLACE(CrashOwn, link_stop, 8);
OBJECT_OWN_PLACE(CrashOwn, link_stops_done, 9);
#define CRASH_OWN(o) OBJECT_OWN(CrashOwn, o)
#define FLIGHT_ANGLE(o) (CRASH_OWN(o)->flight_angle)

/* Kinds $0B and $0D (the wobbling fliers), their own view: the angle and the speed are at CrashOwn's places, the wobble's counts after
   them. Each kind of this file reads the slot's own bytes through its own view. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[4];
    uint8_t unused_4;
    uint8_t wobble_count;               /* frames of wobble left; 0 once it has grown to speed */
    uint8_t wobble_step;                /* the table's byte for the angle's wobble, by the speed's whole part */
} WobbleOwn;
OBJECT_OWN_FITS(WobbleOwn);
OBJECT_OWN_PLACE(WobbleOwn, wobble_count, 5);
OBJECT_OWN_PLACE(WobbleOwn, wobble_step, 6);
#define WOBBLE_COUNT(o) (OBJECT_OWN(WobbleOwn, o)->wobble_count)
#define WOBBLE_STEP(o) (OBJECT_OWN(WobbleOwn, o)->wobble_step)

/* Kind 8, the chain: its own view. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[4];
    uint8_t unused_4;
    uint8_t chain_delay;                /* frames it waits before it moves */
    uint8_t chain_count;                /* the lead's steps, which index the path; a link's delay, the steps back it follows */
} ChainOwn;
OBJECT_OWN_FITS(ChainOwn);
OBJECT_OWN_PLACE(ChainOwn, chain_delay, 5);
OBJECT_OWN_PLACE(ChainOwn, chain_count, 6);
#define CHAIN_DELAY(o) (OBJECT_OWN(ChainOwn, o)->chain_delay)
#define CHAIN_COUNT(o) (OBJECT_OWN(ChainOwn, o)->chain_count)

/* Kind $14, the swinging links: its own view. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t link_angle;                 /* its angle round slot 5 */
    uint16_t link_reach;                /* its reach (8.8) */
    uint16_t link_width;                /* its width (8.8) */
} LinkOwn;
OBJECT_OWN_FITS(LinkOwn);
#define RAIN_DROP(o) (CRASH_OWN(o)->rain_drop)
#define RAIN_PLACE(o) (CRASH_OWN(o)->rain_place)
#define PAIR_ROWS_LEFT(o) (CRASH_OWN(o)->pair_rows_left)
#define PAIR_PROGRESS(o) (CRASH_OWN(o)->pair_progress)
#define LINK_STOP(o) (CRASH_OWN(o)->link_stop)
#define LINK_STOPS_DONE(o) (CRASH_OWN(o)->link_stops_done)
#define LINK_ANGLE(o) (OBJECT_OWN(LinkOwn, o)->link_angle)
static inline uint16_t object_flight_speed(Object *o) { return CRASH_OWN(o)->flight_speed; }
static inline void object_set_flight_speed(Object *o, uint16_t speed) { CRASH_OWN(o)->flight_speed = speed; }
static inline uint16_t object_link_reach(Object *o) { return OBJECT_OWN(LinkOwn, o)->link_reach; }
static inline void object_set_link_reach(Object *o, uint16_t reach) { OBJECT_OWN(LinkOwn, o)->link_reach = reach; }
static inline uint16_t object_link_width(Object *o) { return OBJECT_OWN(LinkOwn, o)->link_width; }
static inline void object_set_link_width(Object *o, uint16_t width) { OBJECT_OWN(LinkOwn, o)->link_width = width; }

/* ---- kind 6, the stopwatch, and kind $10, its aimed form ---- */

/*
 * @routine 01BF:00F RichterKind6CircleStart
 * WHAT IT DOES: Starts kind 6's circle: speed $04E0, its angle the byte of the table by slot, the count $46.
 * WAITS: no.
 */
static void kind6_circle_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_set_flight_speed(o, CIRCLE_SPEED);
    FLIGHT_ANGLE(o) = player_object_kind6_angle(slot);
    o->anim_timer = CIRCLE_START_COUNT;
}

/*
 * @routine 01BF:035 RichterKind6CircleStep
 * WHAT IT DOES: A step of kind 6's circle until the count reaches $73: moved by its speed, its angle 2 on, its velocity from
 * the angle at its speed, the count up.
 * WAITS: no.
 */
static void kind6_circle_step(unsigned slot)
{
    Object *o = &g.objects[slot];
    AngleVelocity v;

    if (o->anim_timer == KIND6_SPIN_END)
        return;
    player_object_move_by_velocity(slot);
    FLIGHT_ANGLE(o) = (uint8_t)(FLIGHT_ANGLE(o) + CIRCLE_ANGLE_STEP);
    v = velocity_from_angle(FLIGHT_ANGLE(o), object_flight_speed(o));
    player_object_set_vx(slot, v.x);
    player_object_set_vy(slot, v.y);
    o->anim_timer++;
}

/* The place kind 6 (and kind $10) takes, by its slot: the table's X and Y. */
static void kind6_take_place(unsigned slot)
{
    Object *o = &g.objects[slot];
    /* RichterKind6Start: the place is (slot less 4) << 2 in a byte, four bytes a place: the place number is the slot less 4 */
    unsigned place = (unsigned)(uint8_t)(slot - FIRST_CRASH_SLOT);

    object_set_px_x(o, player_object_kind6_place_x(place));
    object_set_px_y(o, player_object_kind6_place_y(place));
}

/* Makes slots 4 to 15 all `kind`: the lead (the first of them to run, slot 5) does it for the rest. */
static void crash_make_slots(uint8_t kind)
{
    unsigned other;

    for (other = FIRST_CRASH_SLOT; other != END_OWN_SLOT; other++)
        g.objects[other].kind = kind;
}

/*
 * @routine 01BE:1A5 RichterKind6Start
 * WHAT IT DOES: Kind 6's state 0: the lead (the slot whose place, (slot less 4) << 2, is 4: slot 5, by RichterKind6Start's
 * `place == 4` test) sounds
 * $5F, sets the time-slowing mode, the fade's count and the fade, and makes slots 4 to 15 kind 6; each takes its place from the
 * four bytes of the table by its slot less 4, animation $16, sprite set 1, its circling start, the next state.
 * WAITS: no.
 */
static void kind6_start(unsigned slot)
{
    if (slot == SLOT_KIND6_LEAD) {
        sound_play(SOUND_KIND6);
        g.time_slow_mode = 1;
        g.fade_count = 1;
        g.fade_active = 1;
        crash_make_slots(KIND6);
    }
    kind6_take_place(slot);
    player_object_animation_set(slot, KIND6_ANIMATION);
    g.objects[slot].sprite_set = SPRITE_SET_PLAYER_OBJECTS;
    kind6_circle_start(slot);
    player_object_next_state(slot);
}

/*
 * @routine 01BE:1F6 RichterKind6Circle
 * WHAT IT DOES: Kind 6 circling: a step of the circle, the animation; when the step count reaches $73, animation $0E and the
 * next state.
 * WAITS: no.
 */
static void kind6_circle(unsigned slot)
{
    Object *o = &g.objects[slot];

    kind6_circle_step(slot);
    player_object_animation_tick(slot);
    if (o->anim_timer == KIND6_SPIN_END) {
        o->animation = KIND6_ANIMATION_SPUN;
        player_object_next_state(slot);
    }
}

/*
 * @routine 01BE:20D RichterKind6Hold
 * WHAT IT DOES: Kind 6, once its animation ends: the two timers by its slot (the table's bytes), the next state.
 * WAITS: no.
 */
static void kind6_hold(unsigned slot)
{
    Object *o = &g.objects[slot];
    PlayerKind6Timers timers = player_object_kind6_timers(slot - FIRST_CRASH_SLOT);

    if (!player_object_animation_wait(slot))
        return;
    ANIMATION_TIMER(o) = timers.animation_timer;
    o->anim_timer = timers.timer;
    player_object_next_state(slot);
}

/*
 * @routine 01BE:227 RichterKind6Count
 * WHAT IT DOES: Kind 6 waiting out its two timers, the second counted down each time the first runs out; then animation $0F
 * and the next state.
 * WAITS: no.
 */
static void kind6_count(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--ANIMATION_TIMER(o) != 0)
        return;
    if (o->anim_timer != 0) {
        o->anim_timer--;
        return;
    }
    player_object_animation_set(slot, KIND6_ANIMATION_END);
    player_object_next_state(slot);
}

/*
 * @routine 01BE:23F RichterKind6Wait
 * WHAT IT DOES: Kind 6: the next state once its animation ends.
 * WAITS: no.
 */
static void kind6_wait(unsigned slot)
{
    if (!player_object_animation_wait(slot))
        return;
    player_object_next_state(slot);
}

/*
 * @routine 01BE:247 RichterKind6Gather
 * WHAT IT DOES: Kind 6's state 5: the last (slot $0F), once slots 4 to 15 have all reached state 5, puts them all in state 6
 * with animation $10 and sprite set 3.
 * WAITS: no.
 */
static void kind6_gather(unsigned slot)
{
    unsigned other;

    if (slot != LAST_CRASH_SLOT)
        return;
    for (other = FIRST_CRASH_SLOT; other != END_OWN_SLOT; other++) {
        if (g.objects[other].state != KIND6_STATE_WAIT)
            return;
    }
    for (other = FIRST_CRASH_SLOT; other != END_OWN_SLOT; other++) {
        g.objects[other].state = KIND6_STATE_FADE;
        player_object_animation_set(other, KIND6_ANIMATION_FADE);
        g.objects[other].sprite_set = SPRITE_SET_COMPANION;
    }
}

/*
 * @routine 01BE:275 RichterKind6Fade
 * WHAT IT DOES: Kind 6's last state: rises a pixel a frame until its animation ends; then the fade's count 2, the time-slowing
 * mode off, emptied.
 * WAITS: no.
 */
static void kind6_fade(unsigned slot)
{
    object_add_px_y_in_screen(&g.objects[slot], -1);
    if (!player_object_animation_wait(slot))
        return;
    g.fade_count = FADE_OUT;
    g.time_slow_mode = 0;
    object_clear(slot);
}

/*
 * @routine 01BE:191 RichterKind6Frame
 * WHAT IT DOES: Kind 6, the stopwatch: runs its state's handler (start, circle, hold, count, wait, gather, fade).
 * WAITS: no.
 */
void player_kind6_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind6_start(slot); break;
    case 1: kind6_circle(slot); break;
    case 2: kind6_hold(slot); break;
    case 3: kind6_count(slot); break;
    case 4: kind6_wait(slot); break;
    case 5: kind6_gather(slot); break;
    case 6: kind6_fade(slot); break;
    default:
        /* (RichterKind6States 0xC997, sector $1BE off $197) has seven words, states 0 to 6: C9A5 C9F6 CA0D CA27 CA3F CA47 CA75; the words after them (D9A6, 388A) are not handlers */
        fprintf(stderr, "player_kind6_frame: state %u, the table has 7 states (0 to 6)\n", g.objects[slot].state);
        exit(1);
    }
}

/*
 * @routine 01BF:5C1 RichterKind16Start
 * WHAT IT DOES: Kind $10's state 0: the lead (slot 5) sounds $5F, sets the time-slowing mode 2 and the fade's count 1, and
 * makes slots 4 to 15 kind $10; each takes its place as kind 6's does, sprite attribute $85, its circling start, animation $16
 * started.
 * WAITS: no.
 */
static void kind16_start(unsigned slot)
{
    if (slot == SLOT_KIND6_LEAD) {
        sound_play(SOUND_KIND6);
        g.time_slow_mode = TIME_SLOW_KIND16;
        g.fade_count = 1;
        crash_make_slots(KIND16);
    }
    kind6_take_place(slot);
    g.objects[slot].sprite_attr = KIND16_ATTRIBUTE;
    kind6_circle_start(slot);
    player_object_start_animation(slot, KIND6_ANIMATION);
}

/*
 * @routine 01BF:686 RichterFindTarget
 * WHAT IT DOES: Finds the first enemy (slots $10 to $57) to aim at: its hitbox striking (2), its health's bit 7 clear, on the
 * first screen across and down. False when there is none.
 * WAITS: no.
 */
static bool find_target(unsigned *target)
{
    unsigned other;

    for (other = SLOT_FIRST_ENEMY; other != SLOT_END_ENEMY; other++) {
        const Object *e = &g.objects[other];

        if (e->hitbox_on == STRIKING && !object_health_none(e) && (object_px_x(e) | object_px_y(e)) < 0x100) {
            *target = other;
            return true;
        }
    }
    return false;
}

/*
 * @routine 01BF:60F RichterKind16Aim
 * WHAT IT DOES: Kind $10 waiting out its two timers as kind 6; then animation $16 and, with a target, flies at it (speed $0380
 * at the angle to it), $70 frames, hit kind $0C, hitbox on; with none, animation $0F and the timer cleared; the next state.
 * WAITS: no.
 */
static void kind16_aim(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned target;
    AngleVelocity v;

    if (--ANIMATION_TIMER(o) != 0)
        return;
    if (o->anim_timer != 0) {
        o->anim_timer--;
        return;
    }
    player_object_animation_set(slot, KIND6_ANIMATION);
    if (!find_target(&target)) {
        player_object_animation_set(slot, KIND6_ANIMATION_END);
        o->anim_timer = 0;
        player_object_next_state(slot);
        return;
    }
    v = velocity_from_angle(player_angle_to_object(slot, target), KIND16_AIM_SPEED);
    player_object_set_vx(slot, v.x);
    player_object_set_vy(slot, v.y);
    o->anim_timer = KIND16_AIM_FRAMES;
    HIT_KIND(o) = KIND16_HIT_KIND;
    player_object_hitbox_on(slot);
    player_object_next_state(slot);
}

/*
 * @routine 01BF:655 RichterKind16Fly
 * @routine 01C0:06C RichterObjectNegateVelocityY
 * WHAT IT DOES: (The turn back is the object system's object_negate_velocity_x and _y.) Kind $10 flying at its target: when its animation ends, hitbox and attribute off, the next state; while its
 * timer runs, moved, turned back both ways at $38; at its end stopped, hitbox off, animation $0F.
 * WAITS: no.
 */
static void kind16_fly(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (player_object_animation_ended_after_tick(slot)) {
        o->hitbox_on = 0;
        o->sprite_attr = 0;
        player_object_next_state(slot);
        return;
    }
    if (o->anim_timer == 0) {
        player_object_stop(slot);
        o->hitbox_on = 0;
        o->animation = KIND6_ANIMATION_END;
        return;
    }
    if (o->anim_timer == KIND16_TURN_AT) {
        object_negate_velocity_x(slot);
        object_negate_velocity_y(slot);
    }
    o->anim_timer--;
    player_object_move_by_velocity(slot);
}

/*
 * @routine 01BF:5AD RichterKind16Frame
 * WHAT IT DOES: Kind $10: runs its state's handler (start, then kind 6's circle and hold, aim, fly, kind 6's gather and fade).
 * WAITS: no.
 */
void player_kind16_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind16_start(slot); break;
    case 1: kind6_circle(slot); break;
    case 2: kind6_hold(slot); break;
    case 3: kind16_aim(slot); break;
    case 4: kind16_fly(slot); break;
    case 5: kind6_gather(slot); break;
    case 6: kind6_fade(slot); break;
    default:
        /* (RichterKind16States 0xD5B3, sector $1BF off $5B3) has seven words, states 0 to 6: D5C1 C9F6 CA0D D60F D655 CA47 CA75; the words after them (D9A6, 388A) are not handlers */
        fprintf(stderr, "player_kind16_frame: state %u, the table has 7 states (0 to 6)\n", g.objects[slot].state);
        exit(1);
    }
}

/* ---- kind 11 ($0B), kind 13 ($0D) and kind 8 ---- */

/*
 * @routine 01BE:716 RichterKind11Start
 * WHAT IT DOES: Kind $0B's state 0: once his animation reaches step 2, marked, his facing, his place offset (0, $F8), its angle
 * count up, its angle the byte of the table by slot, hit kind 8, the wobble $40, animation 8 started; sound $3D unless it is
 * kind $0D, then sound $3E.
 * WAITS: no.
 */
static void kind11_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (ANIMATION_AT(richter()) != KIND11_STEP)
        return;
    player_object_mark_then_from_player(slot);
    player_object_at_player(slot, 0, KIND11_START_DOWN);
    object_set_flight_speed(o, (uint16_t)(object_flight_speed(o) + SPEED_ONE_WHOLE));
    FLIGHT_ANGLE(o) = player_object_kind11_angle(slot);
    HIT_KIND(o) = KIND11_HIT_KIND;
    WOBBLE_COUNT(o) = KIND11_WOBBLE_FRAMES;
    player_object_start_animation(slot, KIND11_ANIMATION);
    if (o->kind != KIND_ELEVEN_B)
        sound_play(KIND11_SOUND_OTHER);
    sound_play(KIND11_SOUND);
}

/*
 * @routine 01BE:7E6 RichterKind11Move
 * WHAT IT DOES: Kind $0B on its way: animated, hitbox on, moved with the scroll, then its velocity from its angle (FLIGHT_ANGLE) at
 * the speed (object_flight_speed).
 * WAITS: no.
 */
static void kind11_move(unsigned slot)
{
    Object *o = &g.objects[slot];
    AngleVelocity v;

    player_object_animation_tick(slot);
    player_object_hitbox_on(slot);
    player_object_scroll_and_move(slot);
    v = velocity_from_angle(FLIGHT_ANGLE(o), object_flight_speed(o));
    player_object_set_vx(slot, v.x);
    player_object_set_vy(slot, v.y);
}

/*
 * @routine 01BE:76F RichterKind11Fly
 * WHAT IT DOES: Kind $0B in flight: its angle wobbles by the byte of the table (facing plus WOBBLE_STEP); while its wobble count
 * (WOBBLE_COUNT) is zero or when it counts down to zero it grows: it is unmarked and script 1 (3 for kind $0C) starts on slot 3 when
 * the count reaches zero, the speed grows by $70 (held at $0F00), WOBBLE_STEP the table's byte by its whole part; emptied below the
 * map's second screen or off the screen's sides; else as kind11_move.
 * WAITS: no.
 */
static void kind11_fly(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool grow = true;

    FLIGHT_ANGLE(o) = (uint8_t)(FLIGHT_ANGLE(o) + player_object_kind11_wobble(o->facing_left + WOBBLE_STEP(o)));
    if (WOBBLE_COUNT(o) != 0) {
        if (--WOBBLE_COUNT(o) == 0) {
            player_object_mark_off(slot);
            script_slot_start_sole(SCRIPT_SLOT_EFFECTS, o->kind == KIND_ELEVEN_C ? KIND11_SCRIPT_C : KIND11_SCRIPT);
        } else {
            grow = false;
        }
    }
    if (grow) {
        uint16_t speed = (uint16_t)(object_flight_speed(o) + KIND11_GROW);

        if ((speed >> 8) == KIND11_SPEED_TURN)
            speed &= 0xFF00u;           /* RichterKind11Fly: the speed's high byte equal to $0F after the add clears its low byte */
        object_set_flight_speed(o, speed);
        WOBBLE_STEP(o) = player_object_kind11_wobble_step(speed >> 8);
    }
    if (object_y_screen(o) == 2) {
        object_clear(slot);
        return;
    }
    if (object_px_x(o) >= 0x100 && object_px_x_in_screen(o) >= 0x20 && object_px_x_in_screen(o) < 0xE0) {
        object_clear(slot);
        return;
    }
    kind11_move(slot);
}

/*
 * @routine 01BE:70C RichterKind11Frame
 * WHAT IT DOES: Kind $0B: runs its state's handler (start, fly).
 * WAITS: no.
 */
void player_kind11_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind11_start(slot); break;
    case 1: kind11_fly(slot); break;
    default:
        /* (RichterKind11States 0xCF12, sector $1BE off $712) has two words, states 0 to 1: CF16 CF6F; the words after them (D9A6, 38AD) are not handlers */
        fprintf(stderr, "player_kind11_frame: state %u, the table has 2 states (0 to 1)\n", g.objects[slot].state);
        exit(1);
    }
}

/*
 * @routine 01BF:3B2 RichterKind13Pieces
 * WHAT IT DOES: Places kind $0D's pieces (slots 6 on) round slot 5 by a list of pieces (at least one), each with its Y offset, its X offset
 * (taken from the lead's X when he faces left), and its hitbox; each with its hit kind $0D and its hitbox on. A hitbox byte of 0
 * takes the table's first hitbox, not none.
 * WAITS: no.
 */
static void kind13_pieces(Kind13List list)
{
    unsigned piece = KIND13_FIRST_PIECE;
    unsigned at = 0;
    unsigned count = list.count;

    if (count == 0) {
        /* RichterKind13Pieces counts X down from the list's byte and loops until it reaches 0: a count of 0 would run 256 pieces */
        fprintf(stderr, "kind13_pieces: a list with 0 pieces (the lists have 1 or more)\n");
        exit(1);
    }
    do {
        const Kind13Piece *p = &list.pieces[at];

        player_object_set_y(piece, (uint16_t)(player_object_y(SLOT_KIND13_LEAD) + p->down));
        if (g.objects[SLOT_KIND13_LEAD].facing_left == 0)
            player_object_set_x(piece, (uint16_t)(player_object_x(SLOT_KIND13_LEAD) + p->across));
        else
            player_object_set_x(piece, (uint16_t)(player_object_x(SLOT_KIND13_LEAD) - p->across));
        player_object_hitbox_from(piece, p->hitbox);
        HIT_KIND(&g.objects[piece]) = KIND13_HIT_KIND;
        g.objects[piece].hitbox_on = 1;
        at++;
        piece++;
    } while (--count != 0);
}

/*
 * @routine 01BF:39A RichterKind13Place
 * WHAT IT DOES: Places kind $0D's pieces by its frame: the list of the table by its frame less $6E.
 * WAITS: no.
 */
static void kind13_place(unsigned slot)
{
    /* RichterKind13Place: the list word's index is (frame less $6E) << 1 in a byte, so its place number wraps at 128 as here; the
       reader stops the run for a place past the table */
    kind13_pieces(player_object_kind13_list((uint8_t)(g.objects[slot].frame - KIND13_FIRST_FRAME) & 0x7F));
}

/*
 * @routine 01BF:344 RichterKind13AtPlayer
 * WHAT IT DOES: Kind $0D at his place, moved further across by facing in his states $0B and $0C (the words of the tables).
 * WAITS: no.
 */
static void kind13_at_player(unsigned slot)
{
    uint8_t state = richter()->state;

    player_object_at_player_place(slot);
    if (state == PLAYER_STATE_REACH_A)
        player_object_add_x(slot, player_object_kind13_reach_a(g.objects[slot].facing_left));
    else if (state == PLAYER_STATE_REACH_B)
        player_object_add_x(slot, player_object_kind13_reach_b(g.objects[slot].facing_left));
}

/*
 * @routine 01BF:2EC RichterKind13Start
 * WHAT IT DOES: Kind $0D's state 0 as kind $0B's; once started, speed $0160, the wobble $3C, animation $17.
 * WAITS: no.
 */
static void kind13_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    kind11_start(slot);
    if (o->state == 0)
        return;
    object_set_flight_speed(o, KIND13_SPEED);
    WOBBLE_COUNT(o) = KIND13_WOBBLE;
    player_object_animation_set(slot, KIND13_ANIMATION_GROW);
}

/*
 * @routine 01BF:309 RichterKind13Fly
 * WHAT IT DOES: Kind $0D in flight as kind $0B; when its wobble runs out, the next state, and all but the lead (slot 5) are
 * emptied.
 * WAITS: no.
 */
static void kind13_fly(unsigned slot)
{
    kind11_fly(slot);
    if (WOBBLE_COUNT(&g.objects[slot]) != 0)
        return;
    g.objects[slot].state++;
    if (slot != SLOT_KIND13_LEAD)
        object_clear(slot);
}

/*
 * @routine 01BF:31C RichterKind13Hold
 * WHAT IT DOES: Kind $0D held by him while he attacks (step 1): hit kind $0D, sprite set 1, his facing, animation $15, the next
 * state, at his place, its pieces placed.
 * WAITS: no.
 */
static void kind13_hold(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (SUBSTATE(richter()) != PLAYER_STEP_ATTACK)
        return;
    HIT_KIND(o) = KIND13_HIT_KIND;
    o->sprite_set = SPRITE_SET_PLAYER_OBJECTS;
    player_object_from_player(slot);
    player_object_animation_set(slot, KIND13_ANIMATION);
    o->state++;
    kind13_at_player(slot);
    kind13_place(slot);
}

/*
 * @routine 01BF:377 RichterKind13Swing
 * WHAT IT DOES: Kind $0D swinging: his facing, at his place; its pieces placed while the animation runs; at its end slots from
 * this one to $0E are emptied.
 * WAITS: no.
 */
static void kind13_swing(unsigned slot)
{
    unsigned other;

    player_object_from_player(slot);
    kind13_at_player(slot);
    if (!player_object_animation_ended_after_tick(slot)) {
        kind13_place(slot);
        return;
    }
    for (other = slot; other != KIND13_END_SLOT; other++)
        object_clear(other);
}

/*
 * @routine 01BF:2DE RichterKind13Frame
 * WHAT IT DOES: Kind $0D, the cross's blade: runs its state's handler (start, fly, hold, swing).
 * WAITS: no.
 */
void player_kind13_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind13_start(slot); break;
    case 1: kind13_fly(slot); break;
    case 2: kind13_hold(slot); break;
    case 3: kind13_swing(slot); break;
    default:
        /* (RichterKind13States 0xD2E4, sector $1BF off $2E4) has four words, states 0 to 3: D2EC D309 D31C D377; the words after them (1620, BDCF) are not handlers */
        fprintf(stderr, "player_kind13_frame: state %u, the table has 4 states (0 to 3)\n", g.objects[slot].state);
        exit(1);
    }
}

/* Kind 8's path: the velocities the lead went at (X, Y), by its count, which the links follow: a ring of 64 entries. */
static struct { int16_t vx, vy; } kind8_path[KIND8_PATH_ENTRIES];
STATE_KEEP(kind8_path);

/*
 * @routine 01BF:143 RichterKind8Fly
 * WHAT IT DOES: Kind 8, a chain led by slot 5: each waits out its delay moving with the scroll; the lead wobbles its angle (the
 * byte of the wobble table by facing), grows its speed by $18, moves as kind $0B, and records its velocity in the path by its
 * count; emptied below the map's second screen or off $60-$9F of a side screen. A tail link, while the one before it is out,
 * takes the lead's velocity from the path its own delay back and moves with the scroll; else it is emptied.
 * WAITS: no.
 */
static void kind8_fly(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned index;

    if (CHAIN_DELAY(o) != 0) {
        CHAIN_DELAY(o)--;
        player_object_scroll_and_move(slot);
        return;
    }
    if (slot == SLOT_KIND8_LEAD) {
        FLIGHT_ANGLE(o) = (uint8_t)(FLIGHT_ANGLE(o) + player_object_kind11_wobble(o->facing_left));
        object_set_flight_speed(o, (uint16_t)(object_flight_speed(o) + KIND8_GROW));
        kind11_move(slot);
        /* RichterKind8Fly: the entry is the count << 2 in a byte, four bytes an entry: the count wraps at 64 entries, and the count
           (a byte that goes up every frame) does pass 64 */
        index = CHAIN_COUNT(o) % KIND8_PATH_ENTRIES;
        kind8_path[index].vx = o->vx;
        kind8_path[index].vy = o->vy;
        CHAIN_COUNT(o)++;
        if (object_y_screen(o) == 2) {
            object_clear(slot);
            return;
        }
        if (object_px_x(o) < 0x100)
            return;
        if (object_px_x_in_screen(o) >= 0x60 && object_px_x_in_screen(o) < 0xA0)
            object_clear(slot);
        return;
    }
    if (g.objects[slot - 1].kind == 0) {
        object_clear(slot);
        return;
    }
    /* the same ring: (the lead's count less its own) << 2 in a byte */
    index = (uint8_t)(CHAIN_COUNT(&g.objects[SLOT_KIND8_LEAD]) - CHAIN_COUNT(o)) % KIND8_PATH_ENTRIES;
    o->vx = kind8_path[index].vx;
    o->vy = kind8_path[index].vy;
    player_object_scroll_and_move(slot);
}

/*
 * @routine 01BF:0BA RichterKind8Frame
 * WHAT IT DOES: Kind 8: in flight, as kind8_fly. At state 0: emptied while he is hurt; once he is at step 4 of his throw, the
 * lead (slot 5) makes slots 6 to 15 kind 8; each takes his facing, his place offset (0, $E8), speed $0100 at angle $A4, hit
 * kind $0A, its delay and count the table's byte by slot, marked, animation 6 started, hitbox on; the lead then unmarked, sound 9,
 * sprite set 3, animation $19.
 * WAITS: no.
 */
void player_kind8_frame(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned other;

    if (o->state != 0) {
        kind8_fly(slot);
        return;
    }
    if (richter()->state == STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (!player_flags_against_four())
        return;
    if (slot == SLOT_KIND8_LEAD) {
        for (other = SLOT_KIND8_LEAD + 1; other != END_OWN_SLOT; other++)
            g.objects[other].kind = KIND_CHAIN;
    }
    player_object_from_player(slot);
    player_object_at_player(slot, 0, KIND8_START_DOWN);
    object_set_flight_speed(o, KIND8_SPEED);
    FLIGHT_ANGLE(o) = KIND8_ANGLE;
    HIT_KIND(o) = KIND8_HIT_KIND;
    CHAIN_DELAY(o) = player_object_kind8_delay(slot);
    CHAIN_COUNT(o) = CHAIN_DELAY(o);
    player_object_mark_on(slot);
    player_object_start_animation(slot, KIND8_TAIL_ANIMATION);
    player_object_hitbox_on(slot);
    if (slot != SLOT_KIND8_LEAD)
        return;
    player_object_mark_off(slot);
    sound_play(KIND8_SOUND);
    o->sprite_set = SPRITE_SET_COMPANION;
    player_object_animation_set(slot, KIND8_LEAD_ANIMATION);
}

/* ---- kinds $0E and $0F, the holy water's rain ---- */

/*
 * @routine 01BF:41A RichterKind14Frame
 * WHAT IT DOES: Kind $0E: at state 0, script 2 on slot 3 until his animation reaches step 2; then $A0 frames, sound $33, the
 * raster stage kept and set to 2, the next state. Then, when its frames run out, the raster stage given back and it is emptied;
 * on even wave counts, a drop (kind $0F) in the slot 6 plus its count when free: its place from the four bytes of the table by
 * its other count (X wobbling by the wave counter's low bits), sprite set 1, frame $61, the speeds (X entry 4 by facing, Y
 * entry 5), hit kind $0B, hitbox on; the counts move on (the first below $10, the second counting 0 to 9).
 * WAITS: no.
 */
void player_kind14_frame(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *drop;
    unsigned piece, index;

    if (o->state == 0) {
        if (ANIMATION_AT(richter()) != KIND14_STEP) {
            script_slot_start_sole(SCRIPT_SLOT_EFFECTS, KIND14_SCRIPT);
            return;
        }
        ANIMATION_TIMER(o) = KIND14_FRAMES;
        sound_play(KIND14_SOUND);
        g.kept_raster_stage = g.raster_stage;
        g.raster_stage = KIND14_RASTER;
        player_object_next_state(slot);
        return;
    }
    if (--ANIMATION_TIMER(o) == 0) {
        g.raster_stage = g.kept_raster_stage;
        object_clear(slot);
        return;
    }
    if ((g.wave_counter & 0x01) != 0)
        return;
    piece = (unsigned)(uint8_t)(RAIN_DROP(o) + KIND14_FIRST_DROP);
    drop = &g.objects[piece];
    if (drop->kind != 0)
        return;
    drop->kind = KIND_DROP;
    index = RAIN_PLACE(o);              /* 0 to 15: RAIN_PLACE is kept to $0F below; the readers stop the run for a place past the table */
    object_set_px_y(drop, player_object_kind14_drop_y(index));
    /* the original added the wobble to the X low byte alone, its carry not reaching the high byte; tools/tablegen/gen_player_object.c
       checks that no place's X low byte is within 7 of $100, so the carry never arises and the whole-X add is the same */
    object_set_px_x(drop, (uint16_t)(player_object_kind14_drop_x(index) + (g.wave_counter & 0x07)));
    drop->sprite_set = SPRITE_SET_PLAYER_OBJECTS;
    drop->frame = DROP_FRAME;
    player_set_velocity_x_from_table(piece, DROP_SPEED_X);
    player_negate_velocity_x_if_facing_left(piece);
    player_set_velocity_y_from_table(piece, DROP_SPEED_Y);
    HIT_KIND(drop) = DROP_HIT_KIND;
    player_object_hitbox_on(piece);
    RAIN_PLACE(o) = (uint8_t)((RAIN_PLACE(o) + 1) & 0x0F);      /* RichterKind14Frame: work_e + 1 and $0F */
    /* RichterKind14Frame ends with the drop count's low nibble + 1, +6 from $0A, and $0F: from 0 to 9 it counts up and from 9 goes to
       0. A count of $0A or more would go to 1 to 6 in the original and name a slot past the drops (piece = count + 6 is 6 to 15 only
       for 0 to 9): it stops the run. */
    if (RAIN_DROP(o) >= RAIN_DROPS) {
        fprintf(stderr, "player_kind14_frame: drop count %u, the counts are 0 to %d\n", RAIN_DROP(o), RAIN_DROPS - 1);
        exit(1);
    }
    RAIN_DROP(o) = (uint8_t)(RAIN_DROP(o) + 1 == RAIN_DROPS ? 0 : RAIN_DROP(o) + 1);
}

/*
 * @routine 01BF:511 RichterKind15Shot
 * WHAT IT DOES: When a drop is struck by an object whose hitbox is striking (2 or more), a kind $9C object in the first free
 * slot from $30 to $3F at that object's place, $10 up and wobbling across by the wave counter.
 * WAITS: no.
 */
static void kind15_shot(unsigned other)
{
    int across;
    int target;

    if (g.objects[other].hitbox_on < STRIKING)
        return;
    across = (int)((g.wave_counter >> 3) & 0x1F) - 0x10;
    target = object_find_free(SHOT_FIRST, SHOT_END);
    if (target < 0)
        return;
    g.objects[target].kind = KIND_SHOT;
    player_object_to_point((unsigned)target, (uint16_t)(player_object_x(other) + (uint16_t)across),
                           (uint16_t)(player_object_y(other) - SHOT_RISE));
}

/*
 * @routine 01BF:4DA RichterKind15Frame
 * WHAT IT DOES: Kind $0F, a drop of kind $0E: its frame by its slot's bit 0 and the wave counter (the table's four bytes),
 * marked, moved with the scroll; struck, a shot; emptied below the map; its hitbox on only on every eighth wave count.
 * WAITS: no.
 */
void player_kind15_frame(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->frame = player_object_kind15_frame(((slot & 0x01) ^ g.wave_counter) & 0x03);
    player_object_mark_on(slot);
    player_object_scroll_and_move(slot);
    if (HIT_BY_SLOT(o) != 0)
        kind15_shot(HIT_BY_SLOT(o));
    if (object_y_screen(o) == 1) {
        object_clear(slot);
        return;
    }
    HIT_BY_SLOT(o) = 0;
    o->hitbox_on = 0;
    if ((g.wave_counter & 0x07) == 0)
        o->hitbox_on++;
}

/* ---- kind $11 ---- */

/*
 * @routine 01BF:6A5 RichterKind17Frame
 * WHAT IT DOES: Kind $11, held by him at his steps 2 and 3: otherwise a kind 3 companion is made sure of and it is emptied. At
 * state 0, once his animation reaches step 2, frame $7A, sprite set 1, his facing and place, the next state; then at his place,
 * its sprite attribute by bit 0 of the wave counter (the table's two bytes).
 * WAITS: no.
 */
void player_kind17_frame(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t step = SUBSTATE(richter());

    if (step != KIND17_STEP_FIRST && step != KIND17_STEP_LAST) {
        maria_claim_kind3_slot();                       /* @routine 01C0:045 RichterClaimKind3Slot: the same bytes as Maria's, one routine */
        object_clear(slot);
        return;
    }
    if (o->state != 0) {
        player_object_at_player_place(slot);
        o->sprite_attr = player_object_kind17_attribute(g.wave_counter & 0x01);
        return;
    }
    if (ANIMATION_AT(richter()) != KIND17_STEP_FIRST)
        return;
    o->frame = KIND17_FRAME;
    o->sprite_set = SPRITE_SET_PLAYER_OBJECTS;
    player_object_from_player(slot);
    player_object_at_player_place(slot);
    player_object_next_state(slot);
}

/* ---- kind $12, the pair that crosses the screen ---- */

/*
 * @routine 01BF:793 RichterKind18Pair
 * WHAT IT DOES: The second half of kind $12 (the next slot) at its place: X low and Y low copied.
 * WAITS: no.
 */
static void kind18_pair(unsigned slot)
{
    /* RichterKind18Pair copies OBJ_X_LO and OBJ_Y_LO alone: the pair's screen numbers and fractions stay as they are */
    object_set_px_x_in_screen(&g.objects[slot + 1], object_px_x_in_screen(&g.objects[slot]));
    object_set_px_y_in_screen(&g.objects[slot + 1], object_px_y_in_screen(&g.objects[slot]));
}

/*
 * @routine 01BF:7FC RichterKind18End
 * WHAT IT DOES: Kind $12's rise ends: $24 frames, the next state.
 * WAITS: no.
 */
static void kind18_end(unsigned slot)
{
    g.objects[slot].anim_timer = KIND18_END_FRAMES;
    player_object_next_state(slot);
}

/*
 * @routine 01BF:700 RichterKind18Start
 * WHAT IT DOES: Kind $12's state 0: once his animation reaches step 2, his facing and place, then flies at the screen's point
 * ($80, $50) at speed $0400, animation $18 started.
 * WAITS: no.
 */
static void kind18_start(unsigned slot)
{
    AngleVelocity v;
    uint8_t angle;

    if (ANIMATION_AT(richter()) != KIND18_STEP)
        return;
    player_object_from_player(slot);
    player_object_at_player_place(slot);
    angle = angle_between(player_object_x(slot), player_object_y(slot), KIND18_AIM_X, KIND18_AIM_Y);
    v = velocity_from_angle(angle, KIND18_SPEED);
    player_object_set_vx(slot, v.x);
    player_object_set_vy(slot, v.y);
    player_object_start_animation(slot, KIND18_ANIMATION);
}

/*
 * @routine 01BF:741 RichterKind18Fly
 * WHAT IT DOES: Kind $12 flying to the screen's middle: moved; there ($7C-$83 across, $48-$57 down), stopped; once its
 * animation ends, script 2 on slot 3, both halves get a hitbox $38 by $18 (crossed), on, hit kind $0E, $10 frames, the next
 * state; the second half at its place.
 * WAITS: no.
 */
static void kind18_fly(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *next = &g.objects[slot + 1];

    player_object_move_by_velocity(slot);
    if (object_px_x_in_screen(o) >= 0x7C && object_px_x_in_screen(o) < 0x84 && object_px_y_in_screen(o) >= 0x48 && object_px_y_in_screen(o) < 0x58)
        player_object_stop(slot);
    if (!player_object_animation_wait(slot))
        return;
    script_slot_start_sole(SCRIPT_SLOT_EFFECTS, KIND14_SCRIPT);
    o->hitbox_half_w = KIND18_BOX_LONG;
    next->hitbox_half_h = KIND18_BOX_LONG;
    o->hitbox_half_h = KIND18_BOX_SHORT;
    next->hitbox_half_w = KIND18_BOX_SHORT;
    o->hitbox_on = 1;
    next->hitbox_on = 1;
    HIT_KIND(o) = KIND18_HIT_KIND;
    HIT_KIND(next) = KIND18_HIT_KIND;
    o->anim_timer = KIND18_HOLD;
    o->state++;
    kind18_pair(slot);
}

/*
 * @routine 01BF:7A0 RichterKind18Hold
 * WHAT IT DOES: Kind $12 holding in the middle, marked; when its frames run out, Y speed entry 6, $FF frames, the next state.
 * WAITS: no.
 */
static void kind18_hold(unsigned slot)
{
    Object *o = &g.objects[slot];

    player_object_mark_on(slot);
    if (--o->anim_timer != 0)
        return;
    player_set_velocity_y_from_table(slot, KIND18_SPEED_Y_ENTRY);
    o->anim_timer = KIND18_RISE;
    player_object_next_state(slot);
}

/*
 * @routine 01BF:7B8 RichterKind18Rise
 * WHAT IT DOES: Kind $12 rising (states 3 and 4): when its frames run out, as kind18_end; moved, its half paired; past $80
 * frames left, its Y speed $10 less a frame; off the first screen, back on it with a step of $40 across (in the low byte
 * only) and sound $35 or $36 by bit 7 of the step's sum, paired again; marked.
 * WAITS: no.
 */
static void kind18_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--o->anim_timer == 0) {
        kind18_end(slot);
        return;
    }
    player_object_move_by_velocity(slot);
    kind18_pair(slot);
    if (o->anim_timer >= KIND18_FALL_AT)
        o->vy = (int16_t)(o->vy + KIND18_FALL_BY);      /* RichterKind18Rise adds $FFF0 */
    if (object_px_y(o) >= 0x100) {
        object_set_y_screen(o, 0);
        object_add_px_x_in_screen(o, (int)KIND18_STEP_ACROSS);
        /* the sound is by bit 7 of the X low byte after the add (RichterKind18Rise: the sum's value >> 7), the step $40 added to the
           low byte alone, as there */
        sound_play(player_object_kind18_sound(object_px_x_in_screen(o) >> 7));
        kind18_pair(slot);
    }
    player_object_mark_on(slot);
}

/*
 * @routine 01BF:804 RichterKind18Fade
 * WHAT IT DOES: Kind $12's end begins: $40 rows of points, the count cleared, unmarked, the next state.
 * WAITS: no.
 */
static void kind18_fade(unsigned slot)
{
    PAIR_ROWS_LEFT(&g.objects[slot]) = KIND18_ROWS;
    PAIR_PROGRESS(&g.objects[slot]) = 0;
    player_object_mark_off(slot);
    player_object_next_state(slot);
}

/*
 * @routine 01BF:814 RichterKind18Points
 * WHAT IT DOES: Kind $12's end: eleven points from $6C00 to the stage's clearing of its bit rows each frame, its PAIR_PROGRESS as the
 * progress for each and what the stage leaves kept; when its rows run out, both halves emptied.
 * WAITS: no.
 */
static void kind18_points(unsigned slot)
{
    Object *o = &g.objects[slot];

    PAIR_PROGRESS(o) = player_death_points((TileWord){ DEATH_POINT_END_TILE, 0 }, KIND18_POINTS, PAIR_PROGRESS(o));
    if (--PAIR_ROWS_LEFT(o) != 0)
        return;
    object_clear(slot + 1);
    object_clear(slot);
}

/*
 * @routine 01BF:6EC RichterKind18Frame
 * WHAT IT DOES: Kind $12: runs its state's handler (start, fly, hold, rise, rise, fade, points).
 * WAITS: no.
 */
void player_kind18_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind18_start(slot); break;
    case 1: kind18_fly(slot); break;
    case 2: kind18_hold(slot); break;
    case 3:
    case 4: kind18_rise(slot); break;
    case 5: kind18_fade(slot); break;
    case 6: kind18_points(slot); break;
    default:
        /* (RichterKind18States 0xD6F2, sector $1BF off $6F2) has seven words, states 0 to 6: D700 D741 D7A0 D7B8 D7B8 D804 D814; the words after them (D9A6, 38AD) are not handlers */
        fprintf(stderr, "player_kind18_frame: state %u, the table has 7 states (0 to 6)\n", g.objects[slot].state);
        exit(1);
    }
}

/* ---- kind $13 and its links, kind $14 ---- */

/*
 * @routine 01C0:094 RichterKind19AtPlayer
 * WHAT IT DOES: Kind $13 at him, offset ($F2, $FB).
 * WAITS: no.
 */
static void kind19_at_player(unsigned slot)
{
    player_object_at_player(slot, KIND19_START_ACROSS, KIND19_START_DOWN);
}

/*
 * @routine 01C0:07B RichterKind19Start
 * WHAT IT DOES: Kind $13's state 0: once his animation reaches step 2, frame $12, sprite set 3, his facing, the next state, at
 * him.
 * WAITS: no.
 */
static void kind19_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (ANIMATION_AT(richter()) != KIND19_STEP)
        return;
    o->frame = KIND19_FRAME;
    o->sprite_set = SPRITE_SET_COMPANION;
    player_object_from_player(slot);
    player_object_next_state(slot);
    kind19_at_player(slot);
}

/*
 * @routine 01C0:0A0 RichterKind19Hold
 * WHAT IT DOES: Kind $13 at him; once his step is 0, X speed entry 5 by facing, frame 0, the next state, and slots 6 to 13 copy
 * its place as links (kind $14) with its facing and sprite flip.
 * WAITS: no.
 */
static void kind19_hold(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned link;

    kind19_at_player(slot);
    if (SUBSTATE(richter()) != 0)
        return;
    player_set_velocity_x_from_table(slot, KIND19_SPEED_X);
    player_negate_velocity_x_if_facing_left(slot);
    o->frame = 0;
    player_object_next_state(slot);
    for (link = KIND19_FIRST_LINK; link != KIND19_LINK_END; link++) {
        player_clear_object_in_y_and_copy_place(slot, link);
        g.objects[link].kind = KIND_LINK;
        g.objects[link].facing_left = o->facing_left;
        g.objects[link].sprite_flip = o->sprite_flip;
    }
}

/*
 * @routine 01C0:0D8 RichterKind19Fly
 * WHAT IT DOES: Kind $13 flying: up to 8 times, a stop (LINK_STOP) takes its X speed away; moved with the scroll; its X speed grows
 * by the word of the table by facing; emptied once it is $20 into a screen beside.
 * WAITS: no.
 */
static void kind19_fly(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (LINK_STOPS_DONE(o) < KIND19_STOPS && LINK_STOP(o) != 0) {
        LINK_STOP(o) = 0;
        o->vx = 0;
        LINK_STOPS_DONE(o)++;
    }
    player_object_scroll_and_move(slot);
    o->vx = (int16_t)(o->vx + player_object_kind19_pull(o->facing_left));
    if (object_px_x(o) < 0x100)
        return;
    if (object_px_x_signed(o) < 0) {
        if (object_px_x_in_screen(o) < 0xE0)
            object_clear(slot);
    } else if (object_px_x_in_screen(o) >= 0x20) {
        object_clear(slot);
    }
}

/*
 * @routine 01C0:06F RichterKind19Frame
 * WHAT IT DOES: Kind $13: runs its state's handler (start, hold, fly).
 * WAITS: no.
 */
void player_kind19_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind19_start(slot); break;
    case 1: kind19_hold(slot); break;
    case 2: kind19_fly(slot); break;
    default:
        /* (RichterKind19States 0xD875, sector $1C0 off $075) has three words, states 0 to 2: D87B D8A0 D8D8; the words after them (D9A6, 38AD) are not handlers */
        fprintf(stderr, "player_kind19_frame: state %u, the table has 3 states (0 to 2)\n", g.objects[slot].state);
        exit(1);
    }
}

/*
 * @routine 01C0:182 RichterKind20Struck
 * WHAT IT DOES: Notes on slot 5's LINK_STOP whether the object that tested this link is striking (hitbox 2 or more), clearing the
 * slot of the object that hit it then.
 * WAITS: no.
 */
static void kind20_struck(unsigned slot)
{
    Object *o = &g.objects[slot];

    LINK_STOP(&g.objects[SLOT_KIND20_LEAD]) = 0;
    if (g.objects[HIT_BY_SLOT(o)].hitbox_on >= STRIKING) {
        LINK_STOP(&g.objects[SLOT_KIND20_LEAD]) = 1;
        HIT_BY_SLOT(o) = 0;
    }
}

/*
 * @routine 01C0:198 RichterKind20Swing
 * WHAT IT DOES: A link of kind $14 swinging round slot 5: the strike noted; its reach grows by $0100 to $6000, its
 * width by $40 to $1800; its angle (LINK_ANGLE) 4 on; placed at slot 5 plus the width by the angle's cosine across and the
 * reach by its sine down (the product's high byte, with its sign).
 * WAITS: no.
 */
static void kind20_swing(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t width = object_link_width(o), reach = object_link_reach(o);
    int8_t across, down;

    kind20_struck(slot);
    if (reach < KIND20_REACH_LIMIT)
        reach = (uint16_t)(reach + SPEED_ONE_WHOLE);
    if (width < KIND20_WIDTH_LIMIT)
        width = (uint16_t)(width + KIND20_WIDTH_GROW);
    object_set_link_reach(o, reach);
    object_set_link_width(o, width);
    LINK_ANGLE(o) = (uint8_t)(LINK_ANGLE(o) + KIND20_ANGLE_STEP);
    across = step_whole(scale_by_cosine(LINK_ANGLE(o), width));
    player_object_set_x(slot, (uint16_t)(player_object_x(SLOT_KIND20_LEAD) + (uint16_t)(int16_t)across));
    down = step_whole(scale_by_sine(LINK_ANGLE(o), reach));
    player_object_set_y(slot, (uint16_t)(player_object_y(SLOT_KIND20_LEAD) + (uint16_t)(int16_t)down));
}

/*
 * @routine 01C0:145 RichterKind20Frame
 * WHAT IT DOES: Kind $14, a link swinging round slot 5: emptied once slot 5 is empty; at state 0 its angle the byte of the table
 * by slot, frame $2C, sprite set 1, the next state, the head (slot 6) frame $12, sprite set 3 and sound 9; hit kind $0A, hitbox
 * on. Then as kind20_swing.
 * WAITS: no.
 */
void player_kind20_frame(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[SLOT_KIND20_LEAD].kind == 0) {
        object_clear(slot);
        return;
    }
    if (o->state != 0) {
        kind20_swing(slot);
        return;
    }
    LINK_ANGLE(o) = player_object_kind20_angle(slot);
    o->frame = KIND20_FRAME;
    o->sprite_set = SPRITE_SET_PLAYER_OBJECTS;
    player_object_next_state(slot);
    if (slot == SLOT_KIND20_HEAD) {
        o->frame = KIND20_HEAD_FRAME;
        o->sprite_set = SPRITE_SET_COMPANION;
        sound_play(KIND20_SOUND);
    }
    HIT_KIND(o) = KIND20_HIT_KIND;
    player_object_hitbox_on(slot);
}
