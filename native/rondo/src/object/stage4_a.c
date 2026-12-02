/*
 * stage4_a.c: stage 4's kinds of the objects' overlay at sector 07DA to 07DB, the part from $AA35 to $B300 (the record's
 * stage04_objects_a.c): the scene that locks the player and shatters the water ($3E), the pieces that fall ($3F, $45), the floating
 * lanterns ($42), the palette swap ($44), the swinging ball and its chain ($47, $48), the rising and sinking pictures ($49), the
 * scene that waits for the player and ends the stage ($4A) and the one that expands the lists of part 3 ($4D).
 */
#include "audio/audio.h"
#include "data/stage4_a_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage4.h"
#include "object/stage4_a.h"
#include "system/channels.h"

#define SLOT_FIRST_FREE_20 0x20u
#define SLOT_END_FREE 0x40u
#define SHARDS 0x18u
#define HISTORY 0x20u
#define STAGE_FADE 0x0Cu

/* The history of the swinging ball's angles, newest first: the original kept it in the overlay's own memory, past its tables. */
static uint8_t angle_history[HISTORY];

static void reset_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* The water level from a table of words by the count's low three bits. */
static void water_level(Stage4ATable levels, uint8_t count)
{
    const uint8_t *row = stage4_a_bytes(levels) + ((count & 0x07u) << 1);

    g.level_y_word = (uint16_t)(row[0] | row[1] << 8);
}

/* A step list chosen by a word table, then gravity without a limit and the move (the handlers end in ApplyVelocity). */
static void fall_on_list(unsigned slot, Stage4ATable lists, unsigned number)
{
    object_step_frames(slot, stage4_a_list_by_word(lists, number & 0x7Fu));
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
    const uint8_t *table = stage4_a_bytes(S4A_SHARDS);

    for (unsigned shard = 0; shard < SHARDS; shard++) {
        int to = object_find_free(SLOT_FIRST_FREE_20, SLOT_END_FREE);
        const uint8_t *row = table + (shard << 3);
        Object *p;

        if (to < 0)
            return;
        p = &g.objects[to];
        p->kind = 0x3F;
        p->work_d = row[0];
        p->x_lo = row[1];
        p->y_lo = row[2];
        p->vx_hi = row[3];
        p->vx_lo = row[4];
        p->vy_hi = row[5];
        p->vy_lo = row[6];
        p->work_e = row[7];
    }
}

/*
 * @routine 07DA:3DD ByState07DAABDD
 * @routine 07DA:3F7 LoadAndLockPlayer07DA
 * @routine 07DA:417 StopSoundWhenTimeRuns07DA
 * @routine 07DA:435 FlickerThenShatter07DA
 * @routine 07DA:470 FlickerThenDrop07DA
 * WHAT IT DOES: The scene of the shattering: state 0 loads the record, records the event and locks the player (his work_e $10, start
 * pose 2, work_f 0, attack flags 2) for a wait of $40; state 1 keeps him locked while time is slowed and, once it is not, stops the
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
        g.stage_field_92 = 0;
        o->work_d = 0x40;
        g.objects[0].work_e = 0x10;
        g.start_pose = 0x02;
        g.objects[0].work_f = 0;
        g.hit_attack_flags = 0x02;
        break;
    case 1:
        g.objects[0].work_e = 0x10;
        if (g.time_slow_mode != 0)
            break;
        g.objects[0].work_e = 0xC0;
        sound_stop_all();
        sound_play(0x56);
        g.hit_attack_flags = 0;
        o->state++;
        break;
    case 2:
        if (--o->work_d != 0) {
            water_level(S4A_SHATTER_LEVELS, o->work_d);
            break;
        }
        draw_tile_script(0x03, 0);
        throw_shards();
        o->work_d = 0x80;
        o->state++;
        break;
    case 3:
        if (--o->work_d != 0) {
            water_level(S4A_DROP_LEVELS, o->work_d);
            break;
        }
        g.level_y_word = 0;
        g.time_slow_mode = 0;
        object_clear(0x4B);
        object_start_at_place(0xAA, slot, 0x4B);
        object_clear(slot);
        break;
    default: break;
    }
}

/*
 * @routine 07DA:5BE FallAfterWaitList07DA
 * WHAT IT DOES: State 0 loads the record; then waits out work_e, then steps the list work_d picks and falls.
 * WAITS: no.
 */
void stage4_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        return;
    }
    if (o->work_e != 0) {
        o->work_e--;
        return;
    }
    fall_on_list(slot, S4A_FALL_LISTS, o->work_d);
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
    const uint8_t *speeds = stage4_a_bytes(S4A_LANTERN_SPEEDS);
    const uint8_t *places = stage4_a_bytes(S4A_LANTERN_PLACES);
    unsigned row, sum;

    if (o->state == 0) {
        object_load_record(slot);
        record_object_event(slot);
        row = (uint8_t)(o->start_arg << 3);
        o->work_d = (uint8_t)row;
        o->vx_hi = speeds[row + 1u];
        o->vx_lo = speeds[row];
        o->vy_hi = speeds[row + 3u];
        o->vy_lo = speeds[row + 2u];
        o->x_hi = 0;
        o->y_hi = 0xFF;
        row = (uint8_t)(o->start_arg << 1);
        o->x_lo = places[row];
        o->work_e = places[row];
        o->y_lo = places[row + 1u];
        o->work_f = places[row + 1u];
        if (g.stage_field_83 != 0)
            o->sprite_flip = 0x80;
        return;
    }
    o->frame = 0x29;
    if ((g.wave_counter & 0x03u) == o->start_arg)
        o->frame = 0;
    row = o->work_d;
    if (o->vy_hi < speeds[row + 6u]) {
        sum = (unsigned)o->vy_lo + speeds[row + 4u];
        o->vy_lo = (uint8_t)sum;
        o->vy_hi = (uint8_t)(o->vy_hi + (sum > 0xFFu ? 1u : 0u));
        sum = (unsigned)o->vx_lo - speeds[row + 5u];
        o->vx_hi = (uint8_t)(o->vx_hi - (o->vx_lo < speeds[row + 5u] ? 1u : 0u));
        o->vx_lo = (uint8_t)sum;
    }
    object_apply_velocity(slot);
    if (o->y_hi != 0x01 || o->y_lo < 0x20)
        return;
    o->x_hi = 0;
    o->y_hi = 0xFF;
    o->x_lo = o->work_e;
    o->y_lo = o->work_f;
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
        o->work_d = 0x03;
        return;
    }
    script_slot_start(4, 4, (uint8_t)((o->work_e & 0x01u) + 0x80u));
    if (--o->work_d != 0)
        return;
    o->work_d = 0x03;
    o->work_e ^= 0x01;
}

/*
 * @routine 07DA:75D ByState07DAAF5D
 * @routine 07DA:775 LoadShard07DA
 * @routine 07DA:7A5 CountOutWhenFlagged07DA
 * @routine 07DA:7BF FallWithListByArgument07DA
 * WHAT IT DOES: A shard of the scene: state 0 loads the record with the frame and speeds its start argument picks and a wait of
 * $28; state 1, once stage_field_92 is clear, counts the wait out, records the event and goes on (with sound $4E for number 0);
 * state 2 steps the list its argument picks and falls.
 * WAITS: no.
 */
void stage4_kind_45(unsigned slot)
{
    Object *o = &g.objects[slot];
    const uint8_t *speeds = stage4_a_bytes(S4A_SHARD_SPEEDS);
    unsigned row;

    switch (o->state) {
    case 0:
        object_load_record(slot);
        o->frame = stage4_a_bytes(S4A_SHARD_FRAMES)[o->start_arg];
        o->work_d = 0x28;
        row = (uint8_t)(o->start_arg << 2);
        o->vx_hi = speeds[row + 1u];
        o->vx_lo = speeds[row];
        o->vy_hi = speeds[row + 3u];
        o->vy_lo = speeds[row + 2u];
        break;
    case 1:
        if (g.stage_field_92 != 0 || --o->work_d != 0)
            break;
        record_object_event(slot);
        o->state++;
        if (o->start_arg == 0)
            sound_play(0x4E);
        break;
    case 2:
        fall_on_list(slot, S4A_ARG_LISTS, o->start_arg);
        break;
    default: break;
    }
}

/* @routine 07DB:0DB ShiftAngleHistory07DB: shifts the history along and puts this object's angle first. */
static void shift_angle_history(const Object *o)
{
    for (unsigned i = HISTORY - 1u; i != 0; i--)
        angle_history[i] = angle_history[i - 1u];
    angle_history[0] = o->work_d;
}

/* @routine 07DB:0ED DampSwingAtTurn07DB: when the swing speed changes sign, takes one from the easing, down to 1. */
static void damp_swing_at_turn(Object *o)
{
    if (((o->work_f ^ o->work_h) & 0x80u) == 0 || o->work_i == 0x01)
        return;
    o->work_i--;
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
    unsigned word;

    if (o->work_j != 0) {
        if (o->work_d < 0x40)
            return;
    } else if (o->work_d >= 0x40) {
        return;
    }
    o->work_j ^= 0x01;
    speed = (int16_t)(o->work_f << 8 | o->work_g);
    word = (unsigned)((o->work_f << 8 | o->work_g) - (uint16_t)(speed >> 2)) & 0xFFFFu;
    o->work_f = (uint8_t)(word >> 8);
    o->work_g = (uint8_t)word;
    if ((o->work_f | o->work_g) == 0)
        o->work_i = 0;
}

/* @routine 07DB:151 ClampSwingAngle07DB: keeps the angle between $C0 and $80 round the top: past $80 it stops there, and below 0 it stops at 0. */
static void clamp_swing_angle(Object *o)
{
    if (o->work_d < 0xC0 && o->work_d >= 0x40) {
        if (o->work_d < 0x80)
            return;
        o->work_d = 0x80;
    } else {
        if ((o->work_d & 0x80u) == 0)
            return;
        o->work_d = 0;
    }
    o->work_f = 0;
    o->work_g = 0;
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
    unsigned sum;
    uint8_t carry;

    if (o->state == 0) {
        object_load_record(slot);
        o->work_d = 0x40;
        for (unsigned i = 0; i < HISTORY; i++)
            angle_history[i] = 0x40;
        for (unsigned link = 0; link < 7; link++) {
            unsigned at = slot - 7u + link;

            object_clear(at);
            object_start_at_place(0xC8, slot, at);
            g.objects[at].work_e = (uint8_t)link;
        }
        return;
    }
    object_copy_place(slot - 1u, slot);
    o->vy_hi = 0x08;
    object_apply_velocity_y(slot);
    object_set_velocity_from_angle(o, o->work_d, 0x0800);
    object_apply_velocity(slot);
    if (o->hit_taken != 0) {
        sound_play(0x12);
        o->invuln_timer = 0x20;
        o->work_f = (uint8_t)(o->work_f + stage4_a_bytes(S4A_ORBIT_KICKS)[object_side_of_player(slot) & 0x01u]);
        o->work_i = 0x0A;
    }
    shift_angle_history(o);
    damp_swing_at_turn(o);
    damp_swing_at_bottom(o);
    o->work_h = o->work_f;
    sum = (unsigned)o->work_e + o->work_g;
    carry = sum > 0xFFu ? 1u : 0u;
    o->work_e = (uint8_t)sum;
    o->work_d = (uint8_t)(o->work_d + o->work_f + carry);
    clamp_swing_angle(o);
    if (o->work_d >= 0x40) {
        carry = o->work_g >= o->work_i ? 1u : 0u;
        o->work_g = (uint8_t)(o->work_g - o->work_i);
        o->work_f = (uint8_t)(o->work_f - (carry ? 0u : 1u));
    } else {
        sum = (unsigned)o->work_g + o->work_i;
        o->work_g = (uint8_t)sum;
        o->work_f = (uint8_t)(o->work_f + (sum > 0xFFu ? 1u : 0u));
    }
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
        o->vy_hi = stage4_a_bytes(S4A_LINK_DROPS)[o->work_e];
        object_apply_velocity_y(slot);
        return;
    }
    o->work_d = angle_history[stage4_a_bytes(S4A_LINK_DELAYS)[o->work_e] & (HISTORY - 1u)];
    if (o->work_e == 0)
        return;
    object_copy_place(slot - 1u, slot);
    object_set_velocity_from_angle(o, o->work_d, 0x0800);
    object_apply_velocity(slot);
}

/*
 * @routine 07DB:1F0 ByState07DAB1F0
 * @routine 07DB:20A BobOnList07DAB234
 * @routine 07DB:239 SinkToLineBC07DB
 * WHAT IT DOES: A picture that bobs and sinks, by state: 0 loads the record; 1 steps its list, bobbing on the cosine of a stepping
 * angle at half speed; 2 steps its list and sinks at $0140 to Y $BC, then goes on.
 * WAITS: no.
 */
void stage4_kind_49(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint32_t product;

    switch (o->state) {
    case 0:
        object_load_record(slot);
        break;
    case 1:
        object_step_frames(slot, stage4_a_bytes(S4A_LIST_BOB));
        product = scale_by_cosine(o->work_d, 0x80u);
        o->vy_hi = (uint8_t)(product >> 16);
        o->vy_lo = (uint8_t)(product >> 8);
        object_apply_velocity_y(slot);
        o->work_d++;
        break;
    case 2:
        object_step_frames(slot, stage4_a_bytes(S4A_LIST_BOB));
        o->vy_hi = 0x01;
        o->vy_lo = 0x40;
        object_apply_velocity_y(slot);
        if (o->y_lo < 0xBC)
            break;
        o->y_lo = 0xBC;
        o->state++;
        break;
    default: break;
    }
}

/*
 * @routine 07DB:261 ByState07DAB261
 * @routine 07DB:27B WaitForPlayerState07DB
 * @routine 07DB:2A2 FadeCdAtListEnd07DB
 * @routine 07DB:2BA EndStageAfterCount07DB
 * WHAT IT DOES: The end of the stage, by state: 0 loads the record; 1 steps its list and, once the player is in substate 1, restarts
 * the animation and goes on; 2 steps its list and at its end fades the music out and goes on; 3 counts its wait down by two and at
 * zero asks the mode for its end (event bit 1), sets stage_field_a3 to 9 and clears itself.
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
        object_step_frames(slot, stage4_a_bytes(S4A_LIST_WAIT_PLAYER));
        if (g.objects[0].substate != 0x01)
            break;
        reset_animation(o);
        o->state++;
        break;
    case 2:
        if (object_step_frames(slot, stage4_a_bytes(S4A_LIST_FADE_CD)) != FRAME_LIST_ENDED)
            break;
        music_fade(STAGE_FADE);
        o->state++;
        break;
    case 3:
        o->work_d--;
        if (--o->work_d != 0)
            break;
        g.mode_events |= 0x02;
        g.stage_field_a3 = 0x09;
        object_clear(slot);
        break;
    default: break;
    }
}

/*
 * @routine 07DB:2DB ExpandListsForPart3_07DB
 * WHAT IT DOES: Expands the stage's lists of part 3 and goes back to part 2, then clears the object.
 * WAITS: no.
 */
void stage4_kind_4d(unsigned slot)
{
    g.stage_field_82 = 0x03;
    expand_stage_lists_e();
    g.stage_field_82 = 0x02;
    object_clear(slot);
}
