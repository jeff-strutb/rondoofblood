/*
 * player_items_objects.c: the objects of the items he throws: kind 2 (the knife, thrown in an arc), kind 3 (the boomerang that
 * comes back, with kind 9 trailing it), kind 4 (the flask that breaks into flames, with kind $0A, the flames) and kind 5 (the
 * axes, three at a time, with kind $0C, their other form).
 *
 * Each is made in slot 5, 8 or $0B (up to three at a time) when he uses the item. Its state 0 waits for his animation to reach
 * step 4, takes his facing and place and its speeds from the tables, and starts its flight; the other states are the flight, the
 * landing and the end.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "player/player_objects_internal.h"

enum {
    /* kind 2 */
    KIND2_HIT_KIND = 8, KIND2_ANIMATION = 7, KIND2_ANIMATION_FLYING = 8, KIND2_ANIMATION_DEFLECTED = 0x1C,
    KIND2_SPEED_X_THROWN = 0, KIND2_SPEED_Y_THROWN = 1, KIND2_SPEED_X_DEFLECTED = 7, KIND2_SPEED_Y_DEFLECTED = 2,
    KIND2_FALL_PULL = 0x44, KIND2_SOUND_EVERY = 0x07, SOUND_THROWN_ITEM = 0x06,
    KIND2_START_ACROSS = 0x14, KIND2_START_DOWN = -24,
    /* kind 3 */
    KIND3_HIT_KIND = 9, KIND3_ANIMATION = 9, KIND3_START_ACROSS = 0x0A, KIND3_START_DOWN = -17,
    KIND3_SPEED_X = 1, KIND3_SPEED_Y_BACK = 2, KIND3_RISE_BELOW = -17, KIND3_RISE_STATE_COUNT = 2,
    KIND3_OUT_COUNT = 0x30, KIND3_OUT_TIMER = 0x40, KIND3_BACK_TIMER = 0x60, KIND3_BACK_ANIMATION = 0x0A,
    KIND3_ANIMATION_SLOW_COUNT = 0x0B, KIND3_TRAIL_EVERY = 8, KIND3_TRAIL_KIND = 9, KIND3_COUNT_LAST = 0xFF,
    SOUND_KIND3_FAST = 0x07, SOUND_KIND3_SLOW = 0x08,
    /* kind 9 */
    KIND9_SPEED_Y = 3, KIND9_ANIMATION = 0x0C,
    /* kind 5 and kind $0C */
    KIND5_THROW_SOUND = 0x07, KIND5_THROW_ACROSS = 0x0A, KIND5_THROW_DOWN = -11, KIND5_SPEED_X = 2,
    KIND5_HIT_KIND = 6, KIND5_ANIMATION = 6, KIND5_FRAME = 0x49, KIND5_FRAME_STOPPED = 0x3D, KIND5_STOP_FRAMES = 6,
    KIND5_STUCK_FRAMES = 4, KIND5_DEFLECT_ANIMATION = 0x0D, KIND5_DEFLECT_STATE = 3, KIND5_FIRST = 5,
    KIND5_SECOND_THROW = 8, KIND5_THIRD_THROW = 0x0B, KIND5_THREE = 5, FALL_PULL_38 = 0x38,
    KIND5_STATE_FLY = 1,
    /* kind 4 and its flames, kind $0A */
    KIND4_START_ACROSS = 0x0C, KIND4_START_DOWN = -18, KIND4_SPEED_X_THROWN = 3, KIND4_SPEED_Y_THROWN = 4,
    KIND4_HIT_KIND = 7, KIND4_FRAME = 0x55, KIND4_LAND_FRAME = 0x56, KIND4_LAND_FRAMES = 3, SOUND_KIND4_LAND = 0x05,
    KIND4_ANIMATION_RUN = 0x12, KIND4_ANIMATION_SPLASH = 0x13, KIND4_SPEED_X_RUN = 6, KIND4_SPEED_Y_STEP = 8,
    KIND4_STATE_BURN = 4, KIND4_FLAME_KIND = 0x0A, KIND4_FLAME_STEP = 0x0B, KIND4_FLAMES = 2, KIND4_DROP_PULL = 0x28,
    TILE_STEP = 0x10, TILE_MARKED_FLOOR = 0x20, TILE_WALL = 0x22, TILE_SOLID = 0x31,
    PROBE_AHEAD = 8, PROBE_FEET = 0, PROBE_FAR = 0x10,
    SLOT_PAIR_NEXT = 1
};

/* The own state of kind 3, the boomerang. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t boomerang_count;            /* steps counted; it is emptied at $FF */
    uint8_t boomerang_trail;            /* frames since its last trail object */
} BoomerangOwn;
OBJECT_OWN_FITS(BoomerangOwn);
/* The own state of kind 4, the flask, and of kind $0A, its flames. */
typedef OBJECT_OWN_VIEW {
    uint8_t flask_marked;               /* kind 4: 1 once it landed on a marked floor */
    uint8_t flask_flames;               /* the flames made so far in the line */
} FlaskOwn;
OBJECT_OWN_FITS(FlaskOwn);
#define BOOMERANG_COUNT(o) (OBJECT_OWN(BoomerangOwn, o)->boomerang_count)
#define BOOMERANG_TRAIL(o) (OBJECT_OWN(BoomerangOwn, o)->boomerang_trail)
#define FLASK_MARKED(o) (OBJECT_OWN(FlaskOwn, o)->flask_marked)
#define FLASK_FLAMES(o) (OBJECT_OWN(FlaskOwn, o)->flask_flames)

/*
 * @routine 01BD:5C9 RichterKind2Fly
 * WHAT IT DOES: Kind 2 in flight: with its hitbox on, sound 6 every eighth wave count; deflected (HIT_RESULT 2), hitbox and mark
 * off, the bounce's speeds (X entry 7 by facing, Y entry 2), animation $1C and sound $11; animation 8 once its own ends;
 * hitbox by frame; emptied below the map or off the screen's sides; else moved with the scroll and falling at $44 a frame to
 * $0700.
 * WAITS: no.
 */
static void kind2_fly(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->hitbox_on != 0 && (g.wave_counter & KIND2_SOUND_EVERY) == 0)
        sound_play(SOUND_THROWN_ITEM);
    if (HIT_RESULT(o) == HIT_DEFLECTED) {
        o->hitbox_on = 0;
        HIT_RESULT(o) = 0;
        player_set_velocity_x_from_table(slot, KIND2_SPEED_X_DEFLECTED);
        player_negate_velocity_x_if_facing_left(slot);
        player_set_velocity_y_from_table(slot, KIND2_SPEED_Y_DEFLECTED);
        player_object_animation_set(slot, KIND2_ANIMATION_DEFLECTED);
        sound_play(SOUND_ITEM_DEFLECTED);
    }
    if (player_object_animation_ended_after_tick(slot))
        player_object_animation_set(slot, KIND2_ANIMATION_FLYING);
    player_object_hitbox_by_frame(slot);
    /* RichterKind2Fly tests the bytes of its place one by one: OBJ_Y_HI is 1 (below the map); OBJ_Y_HI is not $FF and OBJ_Y_LO is $F0
       or more; OBJ_X_HI is not 0 and OBJ_X_LO is from $10 to $EF. The regions are the original's, and no one bound gives them. */
    if (object_y_screen(o) == 1) {
        object_clear(slot);
        return;
    }
    if (object_y_screen(o) != 0xFF && object_px_y_in_screen(o) >= 0xF0) {
        object_clear(slot);
        return;
    }
    if (object_x_screen(o) != 0 && object_px_x_in_screen(o) >= 0x10 && object_px_x_in_screen(o) < 0xF0) {
        object_clear(slot);
        return;
    }
    player_object_scroll_and_move(slot);
    player_object_fall_capped(slot, KIND2_FALL_PULL);
}

/*
 * @routine 01BD:57C RichterKind2Frame
 * WHAT IT DOES: Kind 2, an item thrown in an arc: in flight, as kind2_fly; at state 0, emptied while he is hurt; else, once he
 * is at step 4 of his throw, his facing, his place offset ($14, $E8), the throw's speeds (X entry 0 by facing, Y entry 1), hit
 * kind 8, hitbox on, animation 7 started.
 * WAITS: no.
 */
void player_kind2_frame(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        kind2_fly(slot);
        return;
    }
    if (richter()->state == STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (!player_flags_against_four())
        return;
    player_object_from_player(slot);
    player_object_at_player(slot, KIND2_START_ACROSS, KIND2_START_DOWN);
    player_set_velocity_x_from_table(slot, KIND2_SPEED_X_THROWN);
    player_negate_velocity_x_if_facing_left(slot);
    player_set_velocity_y_from_table(slot, KIND2_SPEED_Y_THROWN);
    HIT_KIND(o) = KIND2_HIT_KIND;
    o->hitbox_on++;
    player_object_start_animation(slot, KIND2_ANIMATION);
}

/*
 * @routine 01BD:815 RichterKind3Trail
 * WHAT IT DOES: Every eighth frame by BOOMERANG_TRAIL, a kind 9 object at this one's place in the first free of the next two slots.
 * WAITS: no.
 */
static void kind3_trail(unsigned slot)
{
    unsigned other;

    if (++BOOMERANG_TRAIL(&g.objects[slot]) != KIND3_TRAIL_EVERY)
        return;
    BOOMERANG_TRAIL(&g.objects[slot]) = 0;
    other = slot + 1;
    if (g.objects[other].kind != 0) {
        other++;
        if (g.objects[other].kind != 0)
            return;
    }
    player_clear_object_in_y_and_copy_place(slot, other);
    g.objects[other].kind = KIND3_TRAIL_KIND;
}

/*
 * @routine 01BD:794 RichterKind3Count
 * WHAT IT DOES: Counts kind 3's BOOMERANG_COUNT up (emptied at $FF), its animation the byte of the table by the count's high nibble;
 * sound 7 every sixteenth count, or with animation $0B sound 8 every fourth.
 * WAITS: no.
 */
static void kind3_count(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t count = BOOMERANG_COUNT(o);

    /* RichterKind3Count: the count is a byte, emptied when it reads $FF (before it is counted up), so it never wraps; the table of
       animations is indexed by its high nibble, 0 to 15 */
    if (count == KIND3_COUNT_LAST) {
        object_clear(slot);
        return;
    }
    BOOMERANG_COUNT(o)++;
    o->animation = player_object_kind3_animation(count >> 4);
    if (o->animation == KIND3_ANIMATION_SLOW_COUNT) {
        if ((BOOMERANG_COUNT(o) & 0x03) == 0)
            sound_play(SOUND_KIND3_SLOW);
        return;
    }
    if ((BOOMERANG_COUNT(o) & 0x0F) == 0)
        sound_play(SOUND_KIND3_FAST);
}

/*
 * @routine 01BD:6EA RichterKind3Move
 * WHAT IT DOES: Kind 3 on its way: the trail, the animation, the hitbox, moved with the scroll; its X speed eased by the word
 * of the table by facing until its high byte is the table's top speed, and the next state when the speed's sign turns.
 * WAITS: no.
 */
static void kind3_move(unsigned slot)
{
    Object *o = &g.objects[slot];
    int16_t before;

    kind3_trail(slot);
    player_object_animation_tick(slot);
    player_object_hitbox_on(slot);
    player_object_scroll_and_move(slot);
    if ((int8_t)(o->vx >> 8) == player_object_kind3_top_speed(o->facing_left))
        return;
    before = o->vx;
    o->vx = (int16_t)(before + player_object_kind3_ease(o->facing_left));
    if ((o->vx < 0) != (before < 0))
        o->state++;
}

/*
 * @routine 01BD:6C0 RichterKind3Out
 * WHAT IT DOES: Kind 3's first leg: deflected (HIT_RESULT 2), its count to $30, timer $40, X speed the byte of the table by facing
 * (both bytes), sound $11; then the count, and as kind3_move.
 * WAITS: no.
 */
static void kind3_out(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (HIT_RESULT(o) == HIT_DEFLECTED) {
        BOOMERANG_COUNT(o) = KIND3_OUT_COUNT;
        o->anim_timer = KIND3_OUT_TIMER;
        o->vx = player_object_kind3_deflect_speed(o->facing_left);
        HIT_RESULT(o) = 0;
        sound_play(SOUND_ITEM_DEFLECTED);
    }
    kind3_count(slot);
    kind3_move(slot);
}

/*
 * @routine 01BD:729 RichterKind3Back
 * WHAT IT DOES: Kind 3 coming back: deflected when its timer is out, the bounce (X speed by the facing turned, Y entry 2), timer
 * $60, animation $0A, hitbox off, sound $11, the next state; otherwise the count, and emptied when it meets him or reaches the
 * screen's edge it was thrown from; else as kind3_move.
 * WAITS: no.
 */
static void kind3_back(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool timer_out = o->anim_timer == 0 || --o->anim_timer == 0;

    if (timer_out && HIT_RESULT(o) == HIT_DEFLECTED) {
        /* RichterKind3Back: the bounce's X speed by the facing turned round, as INC and AND #1 of the facing */
        player_object_set_vx(slot, player_object_bounce_speed_x((o->facing_left + 1) & 0x01));
        player_set_velocity_y_from_table(slot, KIND3_SPEED_Y_BACK);
        o->anim_timer = KIND3_BACK_TIMER;
        o->animation = KIND3_BACK_ANIMATION;
        o->hitbox_on = 0;
        sound_play(SOUND_ITEM_DEFLECTED);
        player_object_next_state(slot);
        return;
    }
    HIT_RESULT(o) = 0;
    kind3_count(slot);
    if (player_object_touches_player_box(slot)) {
        object_clear(slot);
        return;
    }
    if (object_x_screen(o) == player_object_kind3_edge_screen(o->facing_left)) {
        object_clear(slot);
        return;
    }
    kind3_move(slot);
}

/*
 * @routine 01BD:786 RichterKind3Drop
 * WHAT IT DOES: Kind 3 after a deflection: falls as player_object_fall38, emptied when its timer runs out.
 * WAITS: no.
 */
static void kind3_drop(unsigned slot)
{
    Object *o = &g.objects[slot];

    player_object_fall38(slot);
    if (o->anim_timer == 0 || --o->anim_timer == 0)
        object_clear(slot);
}

/*
 * @routine 01BD:68F RichterKind3Rise
 * WHAT IT DOES: Kind 3's second state: its count up; emptied while he is hurt; animated, moved with the scroll, held $11 above
 * his Y; the next state when the count reaches 2.
 * WAITS: no.
 */
static void kind3_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    BOOMERANG_COUNT(o)++;
    if (richter()->state == STATE_HURT) {
        object_clear(slot);
        return;
    }
    player_object_animation_tick(slot);
    player_object_scroll_and_move(slot);
    player_object_set_y(slot, (uint16_t)(player_object_y(PLAYER_SLOT) + KIND3_RISE_BELOW));
    if (BOOMERANG_COUNT(o) == KIND3_RISE_STATE_COUNT)
        player_object_next_state(slot);
}

/*
 * @routine 01BD:65D RichterKind3Start
 * WHAT IT DOES: Kind 3's state 0: emptied while he is hurt; once he is at step 4 of his throw, his facing, his place offset
 * ($0A, $EF), X speed entry 1 by facing, hit kind 9, animation 9 started.
 * WAITS: no.
 */
static void kind3_start(unsigned slot)
{
    if (richter()->state == STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (!player_flags_against_four())
        return;
    player_object_from_player(slot);
    player_object_at_player(slot, KIND3_START_ACROSS, KIND3_START_DOWN);
    player_set_velocity_x_from_table(slot, KIND3_SPEED_X);
    player_negate_velocity_x_if_facing_left(slot);
    HIT_KIND(&g.objects[slot]) = KIND3_HIT_KIND;
    player_object_start_animation(slot, KIND3_ANIMATION);
}

/*
 * @routine 01BD:64D RichterKind3Frame
 * WHAT IT DOES: Kind 3, the boomerang: runs its state's handler (start, rise, out, back, drop).
 * WAITS: no.
 */
void player_kind3_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind3_start(slot); break;
    case 1: kind3_rise(slot); break;
    case 2: kind3_out(slot); break;
    case 3: kind3_back(slot); break;
    case 4: kind3_drop(slot); break;
    default:
        /* RichterKind3States (0xC653, sector $1BD off $653) has five words, states 0 to 4: C65D C68F C6C0 C729 C786; the words after
           them (D9A6, A8AD) are not handlers */
        fprintf(stderr, "player_kind3_frame: state %u, the table has 5 states (0 to 4)\n", g.objects[slot].state);
        exit(1);
    }
}

/*
 * @routine 01BE:03B RichterKind9Frame
 * WHAT IT DOES: Kind 9, kind 3's trail: state 0 takes his facing, Y speed entry 3, animation $0C started; then moved with the
 * scroll until its animation ends, and emptied.
 * WAITS: no.
 */
void player_kind9_frame(unsigned slot)
{
    if (g.objects[slot].state == 0) {
        player_object_from_player(slot);
        player_set_velocity_y_from_table(slot, KIND9_SPEED_Y);
        player_object_start_animation(slot, KIND9_ANIMATION);
        return;
    }
    player_object_scroll_and_move(slot);
    if (!player_object_animation_wait(slot))
        return;
    object_clear(slot);
}

/*
 * @routine 01BE:0B6 RichterKind5Throw
 * WHAT IT DOES: Throws a kind 5 (and kind $0C): sound 7, his facing, his place offset ($0A, $F5), X speed entry 2 by facing, hit
 * kind 6, animation 6 started, frame $49.
 * WAITS: no.
 */
void player_kind5_throw(unsigned slot)
{
    Object *o = &g.objects[slot];

    sound_play(KIND5_THROW_SOUND);
    player_object_from_player(slot);
    player_object_at_player(slot, KIND5_THROW_ACROSS, KIND5_THROW_DOWN);
    player_set_velocity_x_from_table(slot, KIND5_SPEED_X);
    player_negate_velocity_x_if_facing_left(slot);
    HIT_KIND(o) = KIND5_HIT_KIND;
    player_object_start_animation(slot, KIND5_ANIMATION);
    o->frame = KIND5_FRAME;
}

/* Kind 5's Y speed by its place among the three (the words of the table), then the throw. */
static void kind5_aim(unsigned slot)
{
    player_object_set_vy(slot, player_object_kind5_speed_y(slot - KIND5_FIRST));
    player_kind5_throw(slot);
}

/*
 * @routine 01BE:078 RichterKind5Spread
 * @routine 01BE:086 RichterKind5Start
 * WHAT IT DOES: Kind 5's state 0: emptied while he is hurt; once he is at step 4 of his throw, the first of three (slots 5, 8,
 * $0B) makes the next two slots kind 5 too; each is aimed by its place and thrown.
 * WAITS: no.
 */
static void kind5_start(unsigned slot)
{
    if (richter()->state == STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (!player_flags_against_four())
        return;
    if (slot == KIND5_FIRST || slot == KIND5_SECOND_THROW || slot == KIND5_THIRD_THROW) {
        g.objects[slot + 1].kind = KIND5_THREE;
        g.objects[slot + 2].kind = KIND5_THREE;
    }
    kind5_aim(slot);
}

/*
 * @routine 01BE:0DF RichterKind5Fly
 * WHAT IT DOES: Kind 5 (and kind $0C) in flight: emptied off range; while the object that tested it is not striking (hitbox 2)
 * or nothing hit it, moved with the scroll, hitbox on, HIT_RESULT cleared. Hit (HIT_RESULT 1): stopped, frame $3D for 6 frames, the
 * next state, hitbox off, or for 4 frames with it on when the hitter's is. Deflected (2): hitbox off, the bounce's X speed by
 * facing, animation $0D, Y entry 2, sound $11, state 3.
 * WAITS: no.
 */
void player_kind5_fly(unsigned slot)
{
    Object *o = &g.objects[slot];

    player_clear_object_if_off_range(slot);
    if (g.objects[HIT_BY_SLOT(o)].hitbox_on == STRIKING) {
        if (HIT_RESULT(o) == HIT_LANDED) {
            player_object_stop_x(slot);
            o->frame = KIND5_FRAME_STOPPED;
            ANIMATION_TIMER(o) = KIND5_STOP_FRAMES;
            o->state++;
            o->hitbox_on = 0;
            if (g.objects[HIT_BY_SLOT(o)].hitbox_on != 0) {
                o->hitbox_on = 1;
                ANIMATION_TIMER(o) = KIND5_STUCK_FRAMES;
            }
            return;
        }
        if (HIT_RESULT(o) == HIT_DEFLECTED) {
            o->hitbox_on = 0;
            player_object_set_vx(slot, player_object_bounce_speed_x(o->facing_left));
            player_object_animation_set(slot, KIND5_DEFLECT_ANIMATION);
            player_set_velocity_y_from_table(slot, KIND2_SPEED_Y_DEFLECTED);
            sound_play(SOUND_ITEM_DEFLECTED);
            o->state = KIND5_DEFLECT_STATE;
            return;
        }
    }
    player_object_scroll_and_move(slot);
    player_object_hitbox_on(slot);
    HIT_RESULT(o) = 0;
}

/*
 * @routine 01BE:152 RichterKind5Stuck
 * WHAT IT DOES: Kind 5 after a hit: moved with the scroll, emptied when its timer runs out.
 * WAITS: no.
 */
void player_kind5_stuck(unsigned slot)
{
    player_object_scroll_and_move(slot);
    if (--ANIMATION_TIMER(&g.objects[slot]) == 0)
        object_clear(slot);
}

/*
 * @routine 01BE:160 RichterObjectFall38
 * WHAT IT DOES: An object falls: emptied off range, moved with the scroll, $38 more Y speed, animated.
 * WAITS: no.
 */
void player_object_fall38(unsigned slot)
{
    player_clear_object_if_off_range(slot);
    player_object_scroll_and_move(slot);
    player_object_fall(slot, FALL_PULL_38);
    player_object_animation_tick(slot);
}

/*
 * @routine 01BE:058 RichterKind5Frame
 * WHAT IT DOES: Kind 5, the axe: runs its state's handler (start, fly, stuck, fall).
 * WAITS: no.
 */
void player_kind5_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind5_start(slot); break;
    case 1: player_kind5_fly(slot); break;
    case 2: player_kind5_stuck(slot); break;
    case 3: player_object_fall38(slot); break;
    default:
        /* RichterKind5States (0xC85E, sector $1BE off $05E) has four words, states 0 to 3: C886 C8DF C952 C960; the words after them
           (0000, FEC0) are not handlers */
        fprintf(stderr, "player_kind5_frame: state %u, the table has 4 states (0 to 3)\n", g.objects[slot].state);
        exit(1);
    }
}

/*
 * @routine 01BF:06D RichterKind12Start
 * WHAT IT DOES: Kind $0C's state 0: thrown as kind 5, then moved down by the word of the table by its place among three, and
 * across by the word by his facing.
 * WAITS: no.
 */
static void kind12_start(unsigned slot)
{
    player_kind5_throw(slot);
    player_object_set_y(slot, (uint16_t)(player_object_y(slot) + player_object_kind12_drop(slot - KIND5_FIRST)));
    player_object_from_player(slot);
    player_object_add_x(slot, player_object_kind12_across(richter()->facing_left));
}

/*
 * @routine 01BF:05F RichterKind12Frame
 * WHAT IT DOES: Kind $0C: runs its state's handler: its start, then kind 5's flight, stuck and fall.
 * WAITS: no.
 */
void player_kind12_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind12_start(slot); break;
    case 1: player_kind5_fly(slot); break;
    case 2: player_kind5_stuck(slot); break;
    case 3: player_object_fall38(slot); break;
    default:
        /* RichterKind12States (0xD065, sector $1BF off $065) has four words, states 0 to 3: D06D C8DF C952 C960; the words after them
           (D9A6, B620) are not handlers */
        fprintf(stderr, "player_kind12_frame: state %u, the table has 4 states (0 to 3)\n", g.objects[slot].state);
        exit(1);
    }
}

/* ---- kind 4, the flask, and kind $0A, its flames ---- */

/*
 * The landing of kind 4: sound 5, set on the floor by the depth of the tile read, stopped, frame $56 for 3 frames, the next
 * state. (Part of RichterKind4LandMarked, which sets FLASK_MARKED first.)
 */
static void kind4_land(unsigned slot, uint8_t depth)
{
    Object *o = &g.objects[slot];

    sound_play(SOUND_KIND4_LAND);
    object_add_px_y_in_screen(o, -(int)depth);
    player_object_stop(slot);
    object_set_y_fraction(o, 0);        /* the Y fraction cleared */
    o->frame = KIND4_LAND_FRAME;
    ANIMATION_TIMER(o) = KIND4_LAND_FRAMES;
    player_object_next_state(slot);
}

/*
 * @routine 01BE:42F RichterKind4LandMarked
 * WHAT IT DOES: Kind 4 lands on a marked floor: FLASK_MARKED 1, then the landing.
 * WAITS: no.
 */
static void kind4_land_marked(unsigned slot, uint8_t depth)
{
    FLASK_MARKED(&g.objects[slot]) = 1;
    kind4_land(slot, depth);
}

/*
 * @routine 01BE:3F1 RichterKind4Fall
 * WHAT IT DOES: Kind 4 in the air: emptied below the map; falling on the first screen, a floor 8 below lands it (marked when
 * the read has bit 5); else a floor at its feet or $10 below lands it; rising or above, a marked floor at its feet lands it;
 * otherwise hitbox on and moved.
 * WAITS: no.
 */
static void kind4_fall(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t found, depth = 0;
    bool feet_only;

    if (object_y_screen(o) == 1) {
        object_clear(slot);
        return;
    }
    feet_only = object_y_screen(o) == 0xFF || o->vy < 0;
    if (!feet_only) {
        found = player_object_probe_below(slot, PROBE_AHEAD, &depth);
        if (found != 0) {
            if ((found & TILE_MARKED_FLOOR) != 0) {
                kind4_land_marked(slot, depth);
                return;
            }
            found = player_object_probe_below(slot, PROBE_FEET, &depth);
            if (found == 0) {
                kind4_land(slot, depth);
                return;
            }
            found = player_object_probe_below(slot, PROBE_FAR, &depth);
            if (found != 0) {
                kind4_land_marked(slot, depth);
                return;
            }
        }
    }
    found = player_object_probe_below(slot, PROBE_FEET, &depth);
    if ((found & TILE_MARKED_FLOOR) != 0) {
        kind4_land_marked(slot, depth);
        return;
    }
    player_object_hit_and_move(slot);
}

/*
 * @routine 01BE:37E RichterKind4Start
 * WHAT IT DOES: Kind 4's state 0: emptied while he is hurt; once he is at step 4 of his throw, his facing, his place offset
 * ($0C, $EE), the throw's speeds (X entry 3 by facing, Y entry 4), hit kind 7, sprite set 1, frame $55, the next state.
 * WAITS: no.
 */
static void kind4_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (richter()->state == STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (!player_flags_against_four())
        return;
    player_object_from_player(slot);
    player_object_at_player(slot, KIND4_START_ACROSS, KIND4_START_DOWN);
    player_set_velocity_x_from_table(slot, KIND4_SPEED_X_THROWN);
    player_negate_velocity_x_if_facing_left(slot);
    player_set_velocity_y_from_table(slot, KIND4_SPEED_Y_THROWN);
    HIT_KIND(o) = KIND4_HIT_KIND;
    o->sprite_set = SPRITE_SET_PLAYER_OBJECTS;
    o->frame = KIND4_FRAME;
    player_object_next_state(slot);
}

/*
 * @routine 01BE:455 RichterKind4Landed
 * WHAT IT DOES: Kind 4 on the floor: hitbox and move; when its timer runs out, landed plain: animation $12, X speed entry 6 by
 * facing, its place kept as its angle (the flames' angle), state 4; landed marked: animation $13, the next state.
 * WAITS: no.
 */
static void kind4_landed(unsigned slot)
{
    Object *o = &g.objects[slot];

    player_object_hit_and_move(slot);
    if (--ANIMATION_TIMER(o) != 0)
        return;
    if (FLASK_MARKED(o) != 0) {
        player_object_animation_set(slot, KIND4_ANIMATION_SPLASH);
        player_object_next_state(slot);
        return;
    }
    player_object_animation_set(slot, KIND4_ANIMATION_RUN);
    player_set_velocity_x_from_table(slot, KIND4_SPEED_X_RUN);
    player_negate_velocity_x_if_facing_left(slot);
    object_set_angle(o, o->x);
    o->state = KIND4_STATE_BURN;
}

/*
 * @routine 01BE:492 RichterKind4Splash
 * WHAT IT DOES: Kind 4 after a marked landing: hitbox and move until the animation ends, then emptied.
 * WAITS: no.
 */
static void kind4_splash(unsigned slot)
{
    player_object_hit_and_move(slot);
    if (!player_object_animation_wait(slot))
        return;
    object_clear(slot);
}

/*
 * @routine 01BE:58F RichterKind4Spawn
 * WHAT IT DOES: At its animation's step $0B, the next slot copies this one as a flame (kind $0A, state 0, animation $12, its
 * count one more), up to two after the first.
 * WAITS: no.
 */
static void kind4_spawn(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *flame = &g.objects[slot + SLOT_PAIR_NEXT];
    unsigned flame_slot = slot + SLOT_PAIR_NEXT;

    if (ANIMATION_AT(o) != KIND4_FLAME_STEP)
        return;
    if (FLASK_FLAMES(o) == KIND4_FLAMES)
        return;
    FLASK_FLAMES(flame) = (uint8_t)(FLASK_FLAMES(o) + 1);
    flame->sprite_flip = o->sprite_flip;
    flame->facing_left = o->facing_left;
    /* RichterKind4Spawn: the flame's OBJ_X_LO and OBJ_X_HI and its angle's two upper bytes (OBJ_WORK_F, _G) are the flask's angle's two
       upper bytes, the ones it kept when it landed (RichterKind4Landed); the flame's X fraction and its angle's fraction (OBJ_WORK_H)
       are the flask's X fraction as it is now. So its place is the flask's X with the pixel replaced by the angle's upper 16 bits, and
       its angle is that same value. */
    flame->x = o->x;
    object_set_px_x(flame, (uint16_t)(object_angle(o) >> 8));
    object_set_angle(flame, flame->x);
    object_set_px_y(flame, object_px_y(o));
    flame->vx = o->vx;
    flame->vy = o->vy;
    flame->sprite_set = o->sprite_set;
    HIT_KIND(flame) = HIT_KIND(o);
    player_object_animation_set(flame_slot, KIND4_ANIMATION_RUN);
    flame->kind = KIND4_FLAME_KIND;
    flame->state = 0;
}

/*
 * @routine 01BE:49D RichterKind4Burn
 * WHAT IT DOES: Kind 4 (and the flames, kind $0A) burning along the floor: emptied when its animation ends; the flames spread;
 * hitbox and move; its angle nudged; a floor 8 below with bit 4 sets Y speed entry 8, otherwise it is raised; a wall at the side
 * by facing (the table's reach, bits 1 and 5) stops it; no floor 8 below, the next state.
 * WAITS: no.
 */
static void kind4_burn(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t found, depth, wall_depth;

    if (player_object_animation_ended_after_tick(slot)) {
        object_clear(slot);
        return;
    }
    kind4_spawn(slot);
    player_object_hit_and_move(slot);
    player_nudge_angle_by_velocity_and_scroll(slot);
    found = player_object_probe_below(slot, PROBE_AHEAD, &depth);
    if (found == 0) {
        player_object_next_state(slot);
        return;
    }
    if ((found & TILE_STEP) != 0)
        player_set_velocity_y_from_table(slot, KIND4_SPEED_Y_STEP);
    else
        player_move_object_up_by_signed(slot, depth);
    found = (uint8_t)player_object_probe(slot, player_object_kind4_wall_reach(o->facing_left), 0, &wall_depth);
    if ((found & TILE_WALL) != 0)
        player_object_stop_x(slot);
}

/*
 * @routine 01BE:531 RichterKind4Drop
 * WHAT IT DOES: A burning kind 4 or flame off the floor's edge: emptied when its animation ends; spread, hitbox and move, angle
 * nudged; a floor 8 below raises it, stops it falling and goes back a state; else it falls at $28 a frame to $0700.
 * WAITS: no.
 */
static void kind4_drop(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t found, depth;

    if (player_object_animation_ended_after_tick(slot)) {
        object_clear(slot);
        return;
    }
    kind4_spawn(slot);
    player_object_hit_and_move(slot);
    player_nudge_angle_by_velocity_and_scroll(slot);
    found = player_object_probe(slot, 0, PROBE_AHEAD, &depth);
    if ((found & TILE_SOLID) == 0) {
        player_object_fall_capped(slot, KIND4_DROP_PULL);
        return;
    }
    player_move_object_up_by_signed(slot, depth);
    object_set_y_fraction(o, 0);        /* the Y fraction cleared */
    player_object_stop_y(slot);
    o->state--;
}

/*
 * @routine 01BE:36C RichterKind4Frame
 * WHAT IT DOES: Kind 4, the flask: runs its state's handler (start, fall, landed, splash, burn, drop).
 * WAITS: no.
 */
void player_kind4_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind4_start(slot); break;
    case 1: kind4_fall(slot); break;
    case 2: kind4_landed(slot); break;
    case 3: kind4_splash(slot); break;
    case 4: kind4_burn(slot); break;
    case 5: kind4_drop(slot); break;
    default:
        /* RichterKind4States (0xCB72, sector $1BE off $372) has six words, states 0 to 5: CB7E CBF1 CC55 CC92 CC9D CD31; the words
           after them (D9A6, A8AD) are not handlers */
        fprintf(stderr, "player_kind4_frame: state %u, the table has 6 states (0 to 5)\n", g.objects[slot].state);
        exit(1);
    }
}

/*
 * @routine 01BE:613 RichterKind10Frame
 * WHAT IT DOES: Kind $0A, a flame of kind 4: runs its state's handler, kind 4's burning (state 0) and dropping (state 1).
 * WAITS: no.
 */
void player_kind10_frame(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: kind4_burn(slot); break;
    case 1: kind4_drop(slot); break;
    default:
        /* RichterKind10States (0xCE19, sector $1BE off $619) has two words, states 0 and 1: CC9D CD31; the words after them (01A2,
           03E0) are not handlers */
        fprintf(stderr, "player_kind10_frame: state %u, the table has 2 states (0 and 1)\n", g.objects[slot].state);
        exit(1);
    }
}
