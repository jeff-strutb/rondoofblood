/*
 * player_crashes.c: the objects of Richter's item crashes, the screen-filling attacks he makes when the crash button is pressed
 * with an item in hand: the stopwatch's (kind 6, and kind $10 aimed at enemies), the axe's chain (kind 8), the cross's burst
 * (kinds $0B and $0D, with the pieces of $0D's blade), the holy water's rain (kinds $0E and $0F), and the kinds $11 to $14.
 *
 * Each crash makes several objects: the first slot made does the setting up and makes the others. Each kind's frame runs its
 * state's handler; the states that several kinds share (the stopwatch's circling, the cross's flight) are written once.
 */
#include "audio/audio.h"
#include "math/math.h"
#include "object/object.h"
#include "player/player_objects_internal.h"
#include "system/channels.h"

enum {
    FIRST_CRASH_SLOT = 4, LAST_CRASH_SLOT = 0x0F,
    SLOT_KIND6_LEAD = 5,                /* the slot the first of kind 6 and kind $10 is made in (the others fill 4 to 15) */
    SLOT_KIND8_LEAD = 5, SLOT_KIND13_LEAD = 5, SLOT_KIND20_LEAD = 5, SLOT_KIND20_HEAD = 6,

    /* kind 6, the stopwatch, and kind $10 */
    KIND6 = 6, KIND16 = 0x10, SOUND_KIND6 = 0x5F, KIND6_ANIMATION = 0x16, KIND6_ANIMATION_SPUN = 0x0E,
    KIND6_ANIMATION_END = 0x0F, KIND6_ANIMATION_FADE = 0x10, KIND6_SPIN_END = 0x73, CIRCLE_START_COUNT = 0x46,
    CIRCLE_SPEED_LOW = 0xE0, CIRCLE_SPEED_HIGH = 4, CIRCLE_ANGLE_STEP = 2, KIND6_STATE_WAIT = 5, KIND6_STATE_FADE = 6,
    FADE_OUT = 2, KIND16_ATTRIBUTE = 0x85, KIND16_HIT_KIND = 0x0C, KIND16_AIM_FRAMES = 0x70, KIND16_AIM_SPEED = 0x0380,
    KIND16_TURN_AT = 0x38, TIME_SLOW_KIND16 = 2,

    /* kind 8, the chain */
    KIND_CHAIN = 8, KIND8_ANGLE = 0xA4, KIND8_HIT_KIND = 0x0A, KIND8_TAIL_ANIMATION = 6, KIND8_LEAD_ANIMATION = 0x19,
    KIND8_SOUND = 0x09, KIND8_START_DOWN = -24, KIND8_GROW = 0x18, KIND8_PATH_ENTRIES = 64,

    /* kinds $0B and $0D */
    KIND11_STEP = 2, KIND11_ANIMATION = 8, KIND11_SOUND_OTHER = 0x3D, KIND11_SOUND = 0x3E, KIND_ELEVEN_B = 0x0D, KIND_ELEVEN_C = 0x0C,
    KIND11_WOBBLE_FRAMES = 0x40, KIND11_HIT_KIND = 8, KIND11_START_DOWN = -8, KIND11_GROW = 0x70, KIND11_SPEED_TURN = 0x0F,
    KIND11_SCRIPT = 1, KIND11_SCRIPT_C = 3,
    KIND13_HIT_KIND = 0x0D, KIND13_ANIMATION_GROW = 0x17, KIND13_ANIMATION = 0x15, KIND13_FIRST_FRAME = 0x6E,
    KIND13_FIRST_PIECE = 6, KIND13_END_SLOT = 0x0F, KIND13_SPEED_LOW = 0x60, KIND13_WOBBLE = 0x3C,
    PLAYER_STATE_REACH_A = 0x0B, PLAYER_STATE_REACH_B = 0x0C,

    /* kinds $0E and $0F */
    KIND14_STEP = 2, KIND14_SCRIPT = 2, KIND14_FRAMES = 0xA0, KIND14_SOUND = 0x33, KIND14_RASTER = 2,
    KIND14_FIRST_DROP = 6, KIND_DROP = 0x0F, DROP_FRAME = 0x61, DROP_HIT_KIND = 0x0B, DROP_SPEED_X = 4, DROP_SPEED_Y = 5,
    KIND_SHOT = 0x9C, SHOT_FIRST = 0x30, SHOT_END = 0x40,

    /* kinds $11 and $12 */
    KIND17_FRAME = 0x7A, KIND17_STEP_FIRST = 2, KIND17_STEP_LAST = 3,
    KIND18_STEP = 2, KIND18_AIM_X = 0x80, KIND18_AIM_Y = 0x50, KIND18_SPEED = 0x0400, KIND18_ANIMATION = 0x18,
    KIND18_BOX_LONG = 0x38, KIND18_BOX_SHORT = 0x18, KIND18_HIT_KIND = 0x0E, KIND18_HOLD = 0x10, KIND18_RISE = 0xFF,
    KIND18_FALL_AT = 0x80, KIND18_END_FRAMES = 0x24, KIND18_ROWS = 0x40, KIND18_POINTS = 0x0B, KIND18_POINT_FIRST = 0x6C00,
    KIND18_SPEED_Y_ENTRY = 6, KIND18_FALL_BY = 0xFFF0, KIND18_STEP_ACROSS = 0x40,

    /* kinds $13 and $14 */
    KIND19_STEP = 2, KIND19_FRAME = 0x12, KIND19_FIRST_LINK = 6, KIND19_LINK_END = 0x0E, KIND_LINK = 0x14,
    KIND19_STOPS = 8, KIND19_START_ACROSS = -14, KIND19_START_DOWN = -5, KIND19_SPEED_X = 5,
    KIND20_FRAME = 0x2C, KIND20_HEAD_FRAME = 0x12, KIND20_SOUND = 0x09, KIND20_HIT_KIND = 0x0A,
    KIND20_REACH_MAX = 0x60, KIND20_WIDTH_MAX = 0x18, KIND20_WIDTH_GROW = 0x40, KIND20_ANGLE_STEP = 4
};

/* ---- kind 6, the stopwatch, and kind $10, its aimed form ---- */

/*
 * @routine 01BF:00F RichterKind6CircleStart
 * WHAT IT DOES: Starts kind 6's circle: speed $04E0, its angle the byte of the table by slot, the count $46.
 * WAITS: no.
 */
static void kind6_circle_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->work_f = CIRCLE_SPEED_LOW;
    o->work_g = CIRCLE_SPEED_HIGH;
    o->work_d = player_object_table8(POT_KIND6_ANGLES, slot);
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
    player_object_apply_velocity(slot);
    o->work_d = (uint8_t)(o->work_d + CIRCLE_ANGLE_STEP);
    v = velocity_from_angle(o->work_d, (uint16_t)(o->work_g << 8 | o->work_f));
    player_object_set_vx(slot, v.x);
    player_object_set_vy(slot, v.y);
    o->anim_timer++;
}

/* The place kind 6 (and kind $10) takes, by its slot: four bytes of the table (X low, X high, Y low, Y high). */
static void kind6_take_place(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned place = (unsigned)(uint8_t)((uint8_t)(slot - FIRST_CRASH_SLOT) << 2);

    o->x_lo = player_object_table8(POT_KIND6_PLACES, place);
    o->x_hi = player_object_table8(POT_KIND6_PLACES, place + 1);
    o->y_lo = player_object_table8(POT_KIND6_PLACES, place + 2);
    o->y_hi = player_object_table8(POT_KIND6_PLACES, place + 3);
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
 * WHAT IT DOES: Kind 6's state 0: the lead (the slot whose place index is 4: slot 5; the record's own header says slot 4) sounds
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
        ANIMATION(o) = KIND6_ANIMATION_SPUN;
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
    unsigned index = (unsigned)(uint8_t)((uint8_t)(slot - FIRST_CRASH_SLOT) << 1);

    if (!player_object_animation_wait(slot))
        return;
    ANIMATION_TIMER(o) = player_object_table8(POT_KIND6_TIMERS, index);
    o->anim_timer = player_object_table8(POT_KIND6_TIMERS, index + 1);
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
    g.objects[slot].y_lo--;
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
    default: break;                     /* the original's table has seven words */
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

        if (e->hitbox_on == STRIKING && !(e->health & 0x80) && (e->x_hi | e->y_hi) == 0) {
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
        ANIMATION(o) = KIND6_ANIMATION_END;
        return;
    }
    if (o->anim_timer == KIND16_TURN_AT) {
        object_negate_velocity_x(slot);
        object_negate_velocity_y(slot);
    }
    o->anim_timer--;
    player_object_apply_velocity(slot);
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
    default: break;                     /* the original's table has seven words */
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
    o->work_g++;
    o->work_d = player_object_table8(POT_KIND11_ANGLES, slot);
    HIT_KIND(o) = KIND11_HIT_KIND;
    o->work_i = KIND11_WOBBLE_FRAMES;
    player_object_start_animation(slot, KIND11_ANIMATION);
    if (o->kind != KIND_ELEVEN_B)
        sound_play(KIND11_SOUND_OTHER);
    sound_play(KIND11_SOUND);
}

/*
 * @routine 01BE:7E6 RichterKind11Move
 * WHAT IT DOES: Kind $0B on its way: animated, hitbox on, moved with the scroll, then its velocity from its angle (work_d) at
 * the speed in work_f and work_g.
 * WAITS: no.
 */
static void kind11_move(unsigned slot)
{
    Object *o = &g.objects[slot];
    AngleVelocity v;

    player_object_animation_tick(slot);
    player_object_hitbox_on(slot);
    player_object_scroll_and_move(slot);
    v = velocity_from_angle(o->work_d, (uint16_t)(o->work_g << 8 | o->work_f));
    player_object_set_vx(slot, v.x);
    player_object_set_vy(slot, v.y);
}

/*
 * @routine 01BE:76F RichterKind11Fly
 * WHAT IT DOES: Kind $0B in flight: its angle wobbles by the byte of the table (facing plus work_j); while its wobble count
 * (work_i) is zero or when it counts down to zero it grows: it is unmarked and script 1 (3 for kind $0C) starts on slot 3 when
 * the count reaches zero, the speed grows by $70 (held at $0F00), work_j the table's byte by its high byte; emptied below the
 * map's second screen or off the screen's sides; else as kind11_move.
 * (The record's header says the count unmarks it while it runs; the code, and the bytes it was made from, do it at the end.)
 * WAITS: no.
 */
static void kind11_fly(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool grow = true;

    o->work_d = (uint8_t)(o->work_d + player_object_table8(POT_KIND11_WOBBLE, o->facing_left + o->work_j));
    if (o->work_i != 0) {
        if (--o->work_i == 0) {
            player_object_mark_off(slot);
            script_slot_start_sole(SCRIPT_SLOT_EFFECTS, o->kind == KIND_ELEVEN_C ? KIND11_SCRIPT_C : KIND11_SCRIPT);
        } else {
            grow = false;
        }
    }
    if (grow) {
        unsigned speed = (unsigned)(o->work_g << 8 | o->work_f) + KIND11_GROW;

        o->work_f = (uint8_t)speed;
        o->work_g = (uint8_t)(speed >> 8);
        if (o->work_g == KIND11_SPEED_TURN)
            o->work_f = 0;
        o->work_j = player_object_table8(POT_KIND11_WOBBLE_STEPS, o->work_g);
    }
    if (o->y_hi == 2) {
        object_clear(slot);
        return;
    }
    if (o->x_hi != 0 && o->x_lo >= 0x20 && o->x_lo < 0xE0) {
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
    default: break;                     /* the original's table has two words */
    }
}

/*
 * @routine 01BF:3B2 RichterKind13Pieces
 * WHAT IT DOES: Places kind $0D's pieces (slots 6 on) round slot 5 by a list: a count, then for each its Y offset, its X offset
 * (taken from the lead's X when he faces left), and its hitbox; each with its hit kind $0D and its hitbox on. A hitbox byte of 0
 * takes the table's first hitbox, not none.
 * WAITS: no.
 */
static void kind13_pieces(const uint8_t *list)
{
    unsigned piece = KIND13_FIRST_PIECE;
    unsigned at = 1;
    unsigned count = list[0];

    do {
        uint16_t down = (uint16_t)(list[at] | list[at + 1] << 8);
        uint16_t across = (uint16_t)(list[at + 2] | list[at + 3] << 8);

        player_object_set_y(piece, (uint16_t)(player_object_y(SLOT_KIND13_LEAD) + down));
        if (g.objects[SLOT_KIND13_LEAD].facing_left == 0)
            player_object_set_x(piece, (uint16_t)(player_object_x(SLOT_KIND13_LEAD) + across));
        else
            player_object_set_x(piece, (uint16_t)(player_object_x(SLOT_KIND13_LEAD) - across));
        player_object_hitbox_from(piece, list[at + 4]);
        HIT_KIND(&g.objects[piece]) = KIND13_HIT_KIND;
        g.objects[piece].hitbox_on = 1;
        at += 5;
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
        player_object_add_x(slot, player_object_table16(POT_KIND13_REACH_A, g.objects[slot].facing_left));
    else if (state == PLAYER_STATE_REACH_B)
        player_object_add_x(slot, player_object_table16(POT_KIND13_REACH_B, g.objects[slot].facing_left));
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
    o->work_f = KIND13_SPEED_LOW;
    o->work_g = 1;
    o->work_i = KIND13_WOBBLE;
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
    if (g.objects[slot].work_i != 0)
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
    default: break;                     /* the original's table has four words */
    }
}

/* Kind 8's path: the speeds the lead went at, four bytes (X low, X high, Y low, Y high) by its count, which the links follow.
   In the original it lay in the overlay's memory ($D1DE, 256 bytes). */
static uint8_t kind8_path[KIND8_PATH_ENTRIES * 4];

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

    if (o->work_i != 0) {
        o->work_i--;
        player_object_scroll_and_move(slot);
        return;
    }
    if (slot == SLOT_KIND8_LEAD) {
        unsigned speed;

        o->work_d = (uint8_t)(o->work_d + player_object_table8(POT_KIND11_WOBBLE, o->facing_left));
        speed = (unsigned)(o->work_g << 8 | o->work_f) + KIND8_GROW;
        o->work_f = (uint8_t)speed;
        o->work_g = (uint8_t)(speed >> 8);
        kind11_move(slot);
        index = (unsigned)(uint8_t)(o->work_j << 2);
        kind8_path[index] = o->vx_lo;
        kind8_path[index + 1] = o->vx_hi;
        kind8_path[index + 2] = o->vy_lo;
        kind8_path[index + 3] = o->vy_hi;
        o->work_j++;
        if (o->y_hi == 2) {
            object_clear(slot);
            return;
        }
        if (o->x_hi == 0)
            return;
        if (o->x_lo >= 0x60 && o->x_lo < 0xA0)
            object_clear(slot);
        return;
    }
    if (g.objects[slot - 1].kind == 0) {
        object_clear(slot);
        return;
    }
    index = (unsigned)(uint8_t)((uint8_t)(g.objects[SLOT_KIND8_LEAD].work_j - o->work_j) << 2);
    o->vx_lo = kind8_path[index];
    o->vx_hi = kind8_path[index + 1];
    o->vy_lo = kind8_path[index + 2];
    o->vy_hi = kind8_path[index + 3];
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
    o->work_f = 0;
    o->work_g = 1;
    o->work_d = KIND8_ANGLE;
    HIT_KIND(o) = KIND8_HIT_KIND;
    o->work_i = player_object_table8(POT_KIND8_DELAYS, slot);
    o->work_j = o->work_i;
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
    unsigned piece, index, count;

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
    piece = (unsigned)(uint8_t)(o->work_d + KIND14_FIRST_DROP);
    drop = &g.objects[piece];
    if (drop->kind != 0)
        return;
    drop->kind = KIND_DROP;
    index = (unsigned)(uint8_t)(o->work_e << 2);
    drop->y_lo = player_object_table8(POT_KIND14_DROPS, index);
    drop->y_hi = player_object_table8(POT_KIND14_DROPS, index + 1);
    drop->x_lo = (uint8_t)((g.wave_counter & 0x07) + player_object_table8(POT_KIND14_DROPS, index + 2));
    drop->x_hi = player_object_table8(POT_KIND14_DROPS, index + 3);
    drop->sprite_set = SPRITE_SET_PLAYER_OBJECTS;
    drop->frame = DROP_FRAME;
    player_set_velocity_x_from_table(piece, DROP_SPEED_X);
    player_negate_velocity_x_if_facing_left(piece);
    player_set_velocity_y_from_table(piece, DROP_SPEED_Y);
    HIT_KIND(drop) = DROP_HIT_KIND;
    player_object_hitbox_on(piece);
    o->work_e = (uint8_t)((o->work_e + 1) & 0x0F);
    /* the other count goes up by one as a decimal digit (a decimal add, then its low digit) */
    count = (unsigned)(o->work_d & 0x0F) + 1;
    if (count >= 0x0A)
        count += 6;
    o->work_d = (uint8_t)(count & 0x0F);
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
                           (uint16_t)(player_object_y(other) + 0xFFF0));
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

    o->frame = player_object_table8(POT_KIND15_FRAMES, ((slot & 0x01) ^ g.wave_counter) & 0x03);
    player_object_mark_on(slot);
    player_object_scroll_and_move(slot);
    if (HIT_BY_SLOT(o) != 0)
        kind15_shot(HIT_BY_SLOT(o));
    if (o->y_hi == 1) {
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
        player_claim_kind3_slot();
        object_clear(slot);
        return;
    }
    if (o->state != 0) {
        player_object_at_player_place(slot);
        o->sprite_attr = player_object_table8(POT_KIND17_ATTRIBUTES, g.wave_counter & 0x01);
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
    g.objects[slot + 1].x_lo = g.objects[slot].x_lo;
    g.objects[slot + 1].y_lo = g.objects[slot].y_lo;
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

    player_object_apply_velocity(slot);
    if (o->x_lo >= 0x7C && o->x_lo < 0x84 && o->y_lo >= 0x48 && o->y_lo < 0x58)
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
    player_object_apply_velocity(slot);
    kind18_pair(slot);
    if (o->anim_timer >= KIND18_FALL_AT)
        player_object_set_vy(slot, (uint16_t)((o->vy_hi << 8 | o->vy_lo) + KIND18_FALL_BY));
    if (o->y_hi != 0) {
        o->y_hi = 0;
        o->x_lo = (uint8_t)(o->x_lo + KIND18_STEP_ACROSS);
        sound_play(player_object_table8(POT_KIND18_SOUNDS, o->x_lo >> 7));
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
    g.objects[slot].work_d = KIND18_ROWS;
    g.objects[slot].work_e = 0;
    player_object_mark_off(slot);
    player_object_next_state(slot);
}

/*
 * @routine 01BF:814 RichterKind18Points
 * WHAT IT DOES: Kind $12's end: eleven points from $6C00 to the stage's clearing of its bit rows each frame, its work_e as the
 * progress for each and what the stage leaves kept; when its rows run out, both halves emptied.
 * WAITS: no.
 */
static void kind18_points(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->work_e = player_death_points(KIND18_POINT_FIRST, KIND18_POINTS, o->work_e);
    if (--o->work_d != 0)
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
    default: break;                     /* the original's table has seven words */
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
 * WHAT IT DOES: Kind $13 flying: up to 8 times, a stop (work_l) takes its X speed away; moved with the scroll; its X speed grows
 * by the word of the table by facing; emptied once it is $20 into a screen beside.
 * WAITS: no.
 */
static void kind19_fly(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->work_m < KIND19_STOPS && o->work_l != 0) {
        o->work_l = 0;
        o->vx_lo = 0;
        o->vx_hi = 0;
        o->work_m++;
    }
    player_object_scroll_and_move(slot);
    player_object_set_vx(slot, (uint16_t)((o->vx_hi << 8 | o->vx_lo) + player_object_table16(POT_KIND19_PULLS, o->facing_left)));
    if (o->x_hi == 0)
        return;
    if (o->x_hi & 0x80) {
        if (o->x_lo < 0xE0)
            object_clear(slot);
    } else if (o->x_lo >= 0x20) {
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
    default: break;                     /* the original's table has three words */
    }
}

/*
 * @routine 01C0:182 RichterKind20Struck
 * WHAT IT DOES: Notes on slot 5's work_l whether the object that tested this link is striking (hitbox 2 or more), clearing the
 * slot of the object that hit it then.
 * WAITS: no.
 */
static void kind20_struck(unsigned slot)
{
    Object *o = &g.objects[slot];

    g.objects[SLOT_KIND20_LEAD].work_l = 0;
    if (g.objects[HIT_BY_SLOT(o)].hitbox_on >= STRIKING) {
        g.objects[SLOT_KIND20_LEAD].work_l = 1;
        HIT_BY_SLOT(o) = 0;
    }
}

/*
 * @routine 01C0:198 RichterKind20Swing
 * WHAT IT DOES: A link of kind $14 swinging round slot 5: the strike noted; its reach (work_f-g) grows by $0100 to $6000, its
 * width (work_h-i) by $40 to $1800; its angle (work_e) 4 on; placed at slot 5 plus the width by the angle's cosine across and the
 * reach by its sine down (the product's high byte, with its sign).
 * WAITS: no.
 */
static void kind20_swing(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t width, reach;
    int8_t across, down;

    kind20_struck(slot);
    if (o->work_g < KIND20_REACH_MAX)
        o->work_g++;
    if (o->work_i < KIND20_WIDTH_MAX) {
        unsigned grown = (unsigned)o->work_h + KIND20_WIDTH_GROW;

        o->work_h = (uint8_t)grown;
        o->work_i = (uint8_t)(o->work_i + (grown >> 8));
    }
    o->work_e = (uint8_t)(o->work_e + KIND20_ANGLE_STEP);
    width = (uint16_t)(o->work_i << 8 | o->work_h);
    reach = (uint16_t)(o->work_g << 8 | o->work_f);
    across = (int8_t)(scale_by_cosine(o->work_e, width) >> 16);
    player_object_set_x(slot, (uint16_t)(player_object_x(SLOT_KIND20_LEAD) + (uint16_t)(int16_t)across));
    down = (int8_t)(scale_by_sine(o->work_e, reach) >> 16);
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
    o->work_e = player_object_table8(POT_KIND20_ANGLES, slot);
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
