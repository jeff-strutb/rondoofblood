/*
 * stage4_a.c: stage 4's kinds of the objects' overlay at sector 07DA to 07DB, the part from $AA35 to $B300 (the record's
 * stage04_objects_a.c): the scene that locks the player and shatters the water ($3E), the pieces that fall ($3F, $45), the floating
 * lanterns ($42), the palette swap ($44), the swinging ball and its chain ($47, $48), the rising and sinking pictures ($49), the
 * scene that waits for the player and ends the stage ($4A) and the one that expands the lists of part 3 ($4D).
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage4_a_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage4.h"
#include "object/stage4_a.h"
#include "system/channels.h"
#include "system/progress.h"

#define SLOT_FIRST_FREE_20 0x20u
#define SLOT_END_FREE 0x40u
#define SHARDS 0x18u
#define HISTORY 0x20u

/* ---- the kinds' own state: one typed view a kind, each name below the view's field for the kinds' code ---- */

/* The kinds that keep one or two counts: kind $3E, the scene of the shattering (frames left of the wait the state counts down);
   kind $3F, a shard that falls after a wait (the list it steps and falls by, frames it waits before it falls); kind $44, the
   palette swap (frames to the next swap, and bit 0: which of the two scripts runs); kind $45, a shard of the scene (frames it waits
   before it goes on); kind $48, a link of the swinging ball's chain (the angle it is placed at from the link below, and its number
   in the chain, 0 the lowest); kind $49, the picture that bobs (the angle whose cosine moves it); kind $4A, the end of the stage
   (its wait, counted down by two). */
typedef OBJECT_OWN_VIEW {
    uint8_t first;
    uint8_t second;
} Stage4Counts;
OBJECT_OWN_FITS(Stage4Counts);
#define SCENE_WAIT(o) (OBJECT_OWN(Stage4Counts, o)->first)
#define FALL_LIST(o) (OBJECT_OWN(Stage4Counts, o)->first)
#define FALL_WAIT(o) (OBJECT_OWN(Stage4Counts, o)->second)
#define SWAP_COUNT(o) (OBJECT_OWN(Stage4Counts, o)->first)
#define SWAP_PHASE(o) (OBJECT_OWN(Stage4Counts, o)->second)
#define SHARD_WAIT(o) (OBJECT_OWN(Stage4Counts, o)->first)
#define LINK_ANGLE(o) (OBJECT_OWN(Stage4Counts, o)->first)
#define LINK_NUMBER(o) (OBJECT_OWN(Stage4Counts, o)->second)
#define BOB_ANGLE(o) (OBJECT_OWN(Stage4Counts, o)->first)
#define END_WAIT(o) (OBJECT_OWN(Stage4Counts, o)->first)
/* Kind $42, the floating lanterns. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;                     /* its number in the speed table: the start argument's low five bits (the original kept the
                                           argument times 8 in a byte) */
    uint16_t home_x;                    /* the whole pixel X it returns to */
    uint16_t home_y;                    /* the whole pixel Y it returns to (above the first screen) */
} Lantern;
OBJECT_OWN_FITS(Lantern);
#define LANTERN_NUMBER(o) (OBJECT_OWN(Lantern, o)->number)
#define LANTERN_HOME_X(o) (OBJECT_OWN(Lantern, o)->home_x)
#define LANTERN_HOME_Y(o) (OBJECT_OWN(Lantern, o)->home_y)
/* Kind $47, the swinging ball. */
typedef OBJECT_OWN_VIEW {
    uint16_t phase;                     /* its angle, 8.8 */
    int16_t speed;                      /* its swing's speed, 8.8 */
    uint8_t side_before;                /* 1 when the swing speed of the frame before was negative (its sign; the original kept the speed's high byte and read only that) */
    uint8_t easing;                     /* what is taken off the speed's turn each frame (0 none; from $0A after a hit) */
    uint8_t passed_bottom;              /* 1 while the angle is on the far side of the bottom ($40) */
} SwingingBall;
OBJECT_OWN_FITS(SwingingBall);
static inline uint16_t object_swing_phase(const Object *o) { return OBJECT_OWN(const SwingingBall, o)->phase; }
static inline void object_set_swing_phase(Object *o, uint16_t phase) { OBJECT_OWN(SwingingBall, o)->phase = phase; }
static inline int16_t object_swing_speed(Object *o) { return OBJECT_OWN(SwingingBall, o)->speed; }
static inline void object_set_swing_speed(Object *o, int16_t speed) { OBJECT_OWN(SwingingBall, o)->speed = speed; }
#define SWING_SIDE_BEFORE(o) (OBJECT_OWN(SwingingBall, o)->side_before)
#define SWING_EASING(o) (OBJECT_OWN(SwingingBall, o)->easing)
#define SWING_PASSED_BOTTOM(o) (OBJECT_OWN(SwingingBall, o)->passed_bottom)

/* The swing's angle (the whole part of the phase), and setting it with the fraction kept. */
static inline uint8_t swing_angle(const Object *o) { return (uint8_t)(object_swing_phase(o) >> 8); }
/* Sets the whole part of the phase (the angle), keeping its fraction as the original did: the fraction is live (the phase takes the
   swing speed's whole 16 bits added every frame). */
static inline void set_swing_angle_whole(Object *o, uint8_t angle)
{
    object_set_swing_phase(o, (uint16_t)step_with_whole((int16_t)object_swing_phase(o), (int8_t)angle));
}

/* The history of the swinging ball's angles, newest first: the original kept it in the overlay's own memory, past its tables. */
static uint8_t angle_history[HISTORY];

static void reset_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* A step list, then gravity without a limit and the move (the handlers end in ApplyVelocity). */
static void fall_on_list(unsigned slot, FrameList list)
{
    object_play_list(slot, list);
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 07DA:4AF ThrowShards07DA
 * WHAT IT DOES: Starts a kind $3F shard in each of up to $18 free slots from $20, its count, place, speeds and wait from a table of
 * eight bytes a shard.
 * WAITS: no.
 */
static void throw_shards(void)
{
    for (unsigned shard = 0; shard < SHARDS; shard++) {
        int to = object_find_free(SLOT_FIRST_FREE_20, SLOT_END_FREE);
        Stage4Shard row = stage4_a_shard(shard);
        Object *p;

        if (to < 0)
            return;
        p = &g.objects[to];
        p->kind = 0x3F;
        FALL_LIST(p) = row.list;
        p->x = (uint32_t)row.x << 8;            /* a slot object_find_free emptied: the rest of the place is zero */
        p->y = (uint32_t)row.y << 8;
        p->vx = row.vx;
        p->vy = row.vy;
        FALL_WAIT(p) = row.wait;
    }
}

/*
 * @routine 07DA:3DD ByState07DAABDD
 * @routine 07DA:3F7 LoadAndLockPlayer07DA
 * @routine 07DA:417 StopSoundWhenTimeRuns07DA
 * @routine 07DA:435 FlickerThenShatter07DA
 * @routine 07DA:470 FlickerThenDrop07DA
 * WHAT IT DOES: The scene of the shattering: state 0 loads the record, records the event and locks the player (his forced pad frames $10, start
 * pose 2, forced pad 0, attack flags 2) for a wait of $40; state 1 keeps him locked while time is slowed and, once it is not, stops the
 * sound, plays $56 and goes on; state 2 counts the wait down flickering the water level and at zero draws tile script 3, throws
 * the shards and waits $80; state 3 counts down flickering and at zero clears the water level and the time slowing, starts a kind
 * $AA object in slot $4B and clears itself.
 * WAITS: no.
 */
void stage4_kind_3e(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        object_load_record(slot);
        record_object_event(slot);
        g.boss_beaten = 0;
        SCENE_WAIT(o) = 0x40;
        PLAYER_PAD_FORCE_FRAMES(&g.objects[0]) = 0x10;
        g.start_pose = 0x02;
        PLAYER_PAD_FORCED(&g.objects[0]) = 0;
        g.hit_attack_flags = 0x02;
        break;
    case 1:
        PLAYER_PAD_FORCE_FRAMES(&g.objects[0]) = 0x10;
        if (g.time_slow_mode != 0)
            break;
        PLAYER_PAD_FORCE_FRAMES(&g.objects[0]) = 0xC0;
        sound_command_stop();             /* JSR $4087 (07DA:435) */
        sound_play(0x56);
        g.hit_attack_flags = 0;
        o->state++;
        break;
    case 2:
        if (--SCENE_WAIT(o) != 0) {
            g.level_y_word = stage4_a_shatter_level(SCENE_WAIT(o));
            break;
        }
        draw_tile_script(o, 0x03, 0);
        throw_shards();
        SCENE_WAIT(o) = 0x80;
        o->state++;
        break;
    case 3:
        if (--SCENE_WAIT(o) != 0) {
            g.level_y_word = stage4_a_drop_level(SCENE_WAIT(o));
            break;
        }
        g.level_y_word = 0;
        g.time_slow_mode = 0;
        object_clear(0x4B);
        object_start_at_place(0xAA, slot, 0x4B);
        object_clear(slot);
        break;
    /* The original's table has 4 entries (0 to 3), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_3e: state %u is past its table of 4 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

/*
 * @routine 07DA:5BE FallAfterWaitList07DA
 * WHAT IT DOES: State 0 loads the record; then waits out FALL_WAIT, then steps the list FALL_LIST picks and falls.
 * WAITS: no.
 */
void stage4_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        return;
    }
    if (FALL_WAIT(o) != 0) {
        FALL_WAIT(o)--;
        return;
    }
    fall_on_list(slot, stage4_a_fall_list(FALL_LIST(o)));
}

/*
 * @routine 07DA:649 FloatingLanterns07DA
 * WHAT IT DOES: State 0 sets it from the tables by its start argument: the speeds, the entry place (off the screen above) and, on
 * later parts, the flip. Then it flickers every fourth frame by its number, slows by the table, moves and returns to its place
 * when low.
 * WAITS: no.
 */
void stage4_kind_42(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4Lantern lantern;

    if (o->state == 0) {
        Stage4LanternPlace place = stage4_a_lantern_place(o->start_arg);

        object_load_record(slot);
        record_object_event(slot);
        LANTERN_NUMBER(o) = (uint8_t)(o->start_arg & 0x1Fu);
        lantern = stage4_a_lantern(LANTERN_NUMBER(o));
        o->vx = lantern.vx;
        o->vy = lantern.vy;
        LANTERN_HOME_X(o) = place.x;
        LANTERN_HOME_Y(o) = (uint16_t)(place.y - 0x100u);       /* the row place.y a screen above the first */
        object_set_px_x(o, LANTERN_HOME_X(o));
        object_set_px_y(o, LANTERN_HOME_Y(o));
        if (g.section_entry != 0)
            o->sprite_flip = 0x80;
        return;
    }
    o->frame = 0x29;
    if ((g.wave_counter & 0x03u) == o->start_arg)
        o->frame = 0;
    lantern = stage4_a_lantern(LANTERN_NUMBER(o));
    if ((uint16_t)o->vy < lantern.y_limit) {      /* the Y speed (read as unsigned, as the original's byte compare) under the limit */
        o->vy = (int16_t)(o->vy + lantern.y_step);
        o->vx = (int16_t)(o->vx - lantern.x_step);
    }
    object_apply_velocity(slot);
    if (object_px_y(o) < 0x120u || object_px_y(o) >= 0x200u)    /* Y's screen is 1 and its low byte $20 or more */
        return;
    object_set_px_x(o, LANTERN_HOME_X(o));
    object_set_px_y(o, LANTERN_HOME_Y(o));
}

/*
 * @routine 07DA:72D PaletteSwapEveryThird07DA
 * WHAT IT DOES: State 0 loads the record with a count of 3. Then each frame starts script $80 or $81 in script slot 4 and swaps
 * which every third frame.
 * WAITS: no.
 */
void stage4_kind_44(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        SWAP_COUNT(o) = 0x03;
        return;
    }
    script_slot_start(4, 4, (uint8_t)((SWAP_PHASE(o) & 0x01u) + 0x80u));
    if (--SWAP_COUNT(o) != 0)
        return;
    SWAP_COUNT(o) = 0x03;
    SWAP_PHASE(o) ^= 0x01;
}

/*
 * @routine 07DA:75D ByState07DAAF5D
 * @routine 07DA:775 LoadShard07DA
 * @routine 07DA:7A5 CountOutWhenFlagged07DA
 * @routine 07DA:7BF FallWithListByArgument07DA
 * WHAT IT DOES: A shard of the scene: state 0 loads the record with the frame and speeds its start argument picks and a wait of
 * $28; state 1, once boss_beaten is clear, counts the wait out, records the event and goes on (with sound $4E for number 0);
 * state 2 steps the list its argument picks and falls.
 * WAITS: no.
 */
void stage4_kind_45(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: {
        Stage4Velocity speed = stage4_a_shard_speed(o->start_arg);

        object_load_record(slot);
        o->frame = stage4_a_shard_frame(o->start_arg);
        SHARD_WAIT(o) = 0x28;
        o->vx = speed.vx;
        o->vy = speed.vy;
        break;
    }
    case 1:
        if (g.boss_beaten != 0 || --SHARD_WAIT(o) != 0)
            break;
        record_object_event(slot);
        o->state++;
        if (o->start_arg == 0)
            sound_play(0x4E);
        break;
    case 2:
        fall_on_list(slot, stage4_a_arg_list(o->start_arg));
        break;
    /* The original's table has 3 entries (0 to 2), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_45: state %u is past its table of 3 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

/* @routine 07DB:0DB ShiftAngleHistory07DB: shifts the history along and puts this object's angle first. */
static void shift_angle_history(const Object *o)
{
    for (unsigned i = HISTORY - 1u; i != 0; i--)
        angle_history[i] = angle_history[i - 1u];
    angle_history[0] = swing_angle(o);
}

/* @routine 07DB:0ED DampSwingAtTurn07DB: when the swing speed changes sign, takes one from the easing, down to 1. */
static void damp_swing_at_turn(Object *o)
{
    if ((object_swing_speed(o) < 0) == (SWING_SIDE_BEFORE(o) != 0) || SWING_EASING(o) == 0x01)
        return;
    SWING_EASING(o)--;
}

/*
 * @routine 07DB:100 DampSwingAtBottom07DB
 * WHAT IT DOES: Each time the angle passes the bottom ($40), takes a quarter (the swing word over 4, its sign kept) off the swing
 * speed, stopping the easing at zero.
 * WAITS: no.
 */
static void damp_swing_at_bottom(Object *o)
{
    int16_t speed;

    if (SWING_PASSED_BOTTOM(o) != 0) {
        if (swing_angle(o) < 0x40)
            return;
    } else if (swing_angle(o) >= 0x40) {
        return;
    }
    SWING_PASSED_BOTTOM(o) ^= 0x01;
    speed = object_swing_speed(o);
    speed = (int16_t)(speed - (speed >> 2));
    object_set_swing_speed(o, speed);
    if (speed == 0)
        SWING_EASING(o) = 0;
}

/* @routine 07DB:151 ClampSwingAngle07DB: keeps the angle between $C0 and $80 round the top: past $80 it stops there, and below 0 it stops at 0. */
static void clamp_swing_angle(Object *o)
{
    if (swing_angle(o) < 0xC0 && swing_angle(o) >= 0x40) {
        if (swing_angle(o) < 0x80)
            return;
        set_swing_angle_whole(o, 0x80);     /* the angle $80, the phase's fraction stays (live) */
    } else {
        if ((swing_angle(o) & 0x80u) == 0)
            return;
        set_swing_angle_whole(o, 0);        /* the angle 0, the fraction stays (live) */
    }
    object_set_swing_speed(o, 0);
}

/*
 * @routine 07DB:010 TrailedOrbit07DB
 * WHAT IT DOES: State 0 loads the record, fills the angle history with $40 and starts seven kind $C8 links in the slots below,
 * numbered. Then it follows the object in the slot below, orbiting it: a hit kicks the swing by the side of the player, and the
 * swing eases back.
 * WAITS: no.
 */
void stage4_kind_47(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        object_set_swing_phase(o, 0x4000);      /* whole: state 0 of an emptied slot, the fraction is 0 */
        for (unsigned i = 0; i < HISTORY; i++)
            angle_history[i] = 0x40;
        for (unsigned link = 0; link < 7; link++) {
            unsigned at = slot - 7u + link;

            object_clear(at);
            object_start_at_place(0xC8, slot, at);
            LINK_NUMBER(&g.objects[at]) = (uint8_t)link;
        }
        return;
    }
    object_copy_place(slot - 1u, slot);
    object_set_vy_whole(o, 8);      /* the fraction stays: live (the angle's velocity of the frame before) */
    object_apply_velocity_y(slot);
    object_set_velocity_from_angle(o, swing_angle(o), 0x0800);
    object_apply_velocity(slot);
    if (o->hit_taken != 0) {
        sound_play(0x12);
        o->invuln_timer = 0x20;
        object_set_swing_speed(o, (int16_t)(object_swing_speed(o) + stage4_a_orbit_kick(object_left_of_player(slot))));    /* the kick is added to the speed's whole part */
        SWING_EASING(o) = 0x0A;
    }
    shift_angle_history(o);
    damp_swing_at_turn(o);
    damp_swing_at_bottom(o);
    SWING_SIDE_BEFORE(o) = object_swing_speed(o) < 0 ? 1u : 0u;
    object_set_swing_phase(o, (uint16_t)(object_swing_phase(o) + (uint16_t)object_swing_speed(o)));
    clamp_swing_angle(o);
    if (swing_angle(o) >= 0x40)
        object_set_swing_speed(o, (int16_t)(object_swing_speed(o) - SWING_EASING(o)));
    else
        object_set_swing_speed(o, (int16_t)(object_swing_speed(o) + SWING_EASING(o)));
}

/*
 * @routine 07DB:184 LinkLoadThenFollow07DB
 * @routine 07DB:1A0 LinkFollowChain07DB
 * WHAT IT DOES: A link of the swinging ball's chain. State 0 loads the record and drops by the link's number; later it takes the
 * angle from the history at its link's delay and (but the first) places itself at that angle from the link below, at radius $0800.
 * WAITS: no.
 */
void stage4_kind_48(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        o->vy = stage4_a_link_drop(LINK_NUMBER(o));     /* whole: the link was started in a slot object_clear emptied, the fraction is 0 */
        object_apply_velocity_y(slot);
        return;
    }
    LINK_ANGLE(o) = angle_history[stage4_a_link_delay(LINK_NUMBER(o)) & (HISTORY - 1u)];
    if (LINK_NUMBER(o) == 0)
        return;
    object_copy_place(slot - 1u, slot);
    object_set_velocity_from_angle(o, LINK_ANGLE(o), 0x0800);
    object_apply_velocity(slot);
}

/*
 * @routine 07DB:1F0 ByState07DAB1F0
 * @routine 07DB:20A BobOnList07DAB234
 * @routine 07DB:239 SinkToLineBC07DB
 * WHAT IT DOES: A picture that bobs and sinks, by state: 0 loads the record; 1 steps its list, bobbing on the cosine of a stepping
 * angle at half speed; 2 steps its list and sinks at $0140 to Y $BC, then goes on; 3 does nothing.
 * WAITS: no.
 */
void stage4_kind_49(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        object_load_record(slot);
        break;
    case 1:
        object_play_list(slot, stage4_a_bob_list());
        o->vy = scale_by_cosine(BOB_ANGLE(o), 0x80u);
        object_apply_velocity_y(slot);
        BOB_ANGLE(o)++;
        break;
    case 2:
        object_play_list(slot, stage4_a_bob_list());
        o->vy = 0x0140;
        object_apply_velocity_y(slot);
        if (object_px_y_in_screen(o) < 0xBC)
            break;
        object_set_px_y_in_screen(o, 0xBC);
        o->state++;
        break;
    case 3:                             /* the table's fourth entry is the routine at 07DB:233, a bare RTS (stage04_objects_a.c: ByState07DAB1F0, table $B202) */
        break;
    /* The original's table has 4 entries (0 to 3), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_49: state %u is past its table of 4 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

/*
 * @routine 07DB:261 ByState07DAB261
 * @routine 07DB:27B WaitForPlayerState07DB
 * @routine 07DB:2A2 FadeCdAtListEnd07DB
 * @routine 07DB:2BA EndStageAfterCount07DB
 * WHAT IT DOES: The end of the stage, by state: 0 loads the record; 1 steps its list and, once the player is in substate 1, restarts
 * the animation and goes on; 2 steps its list and at its end fades the music out and goes on; 3 counts its wait down by two and at
 * zero asks the mode for its end (event bit 1), sets entry_after_screen to 9 and clears itself.
 * WAITS: no.
 */
void stage4_kind_4a(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        object_load_record(slot);
        break;
    case 1:
        object_play_list(slot, stage4_a_wait_player_list());
        if (g.objects[0].substate != 0x01)
            break;
        reset_animation(o);
        o->state++;
        break;
    case 2:
        if (object_play_list(slot, stage4_a_fade_list()) != FRAME_LIST_ENDED)
            break;
        music_fade(MUSIC_FADE_CD_SHORT);
        o->state++;
        break;
    case 3:
        END_WAIT(o)--;
        if (--END_WAIT(o) != 0)
            break;
        g.mode_events |= 0x02;
        g.entry_after_screen = 0x09;
        object_clear(slot);
        break;
    /* The original's table has 4 entries (0 to 3), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_4a: state %u is past its table of 4 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

/*
 * @routine 07DB:2DB ExpandListsForPart3_07DB
 * WHAT IT DOES: Expands the stage's lists of part 3 and goes back to part 2, then clears the object.
 * WAITS: no.
 */
void stage4_kind_4d(unsigned slot)
{
    g.section_index = 0x03;
    expand_stage_lists_e();
    g.section_index = 0x02;
    object_clear(slot);
}
