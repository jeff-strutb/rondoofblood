/*
 * items.c: the common objects of the objects' overlay (the record's src/rondo/object/object_dispatch.c, 0519:329 to 0519:7E6 and
 * 051A:12E to 051A:1FC): the things a stage's enemies drop and the ones that fall, bounce and wait: how an item starts, falls,
 * lands, is taken or goes. Every stage overlay carries them at the same places in the objects' banks; what differs by stage is
 * the table of effects an item has when it is taken, which the stage's own file holds (stage1_items.c).
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/item_views.h"
#include "object/object.h"
#include "system/channels.h"
#include "system/progress.h"

/* The score blend of the stage's rows (hud/number_blend.c: BlendStageScoreAddRows). */
void score_add_blend(void);

#define HURT_STATE 5u                   /* the state an object that took a hit of 1 to 4 goes to */
#define HIT_LIMIT 5u
#define BLINK_FROM 0x18u                /* the hit timer from which an object blinks */
#define BLINK_ATTRIBUTE 0x86u
#define BLINK_BEAT 0x02u
#define KIND_CHANGE_SOUND 0x0Bu
#define KIND_88 0x88u
#define KIND_84 0x84u
#define KIND_93 0x93u
#define KIND_SCORE_MARKER 0x9Fu
#define KIND_RELEASED 0x9Bu
#define FIRST_RELEASE_SLOT 0x50u
#define END_RELEASE_SLOT 0x54u
#define PROBE_HEIGHT_FIRST 0u
#define PROBE_HEIGHT_CLEAR 2u
#define FLICKER_BIT 0x02u
#define HEARTS_MOST 99u
#define PICKUP_SCORES 128u              /* item_pickup_score has 128 words (data/object_data.h); the original wraps the doubled marker value in a byte (a value of 128 or more wraps to value - 128: explicit branch in item_score_marker) */
#define THROWN_ROWS 64u                 /* item_thrown_vx/vy have 64 rows; the rows written are 0 to 8 (stage files, grep THROWN_ROW) */

/* A state past the last the handler table has: stops the run with the routine, the state and the limit. */
static void item_state_stop(const char *routine, unsigned state, unsigned last)
{
    fprintf(stderr, "rondo: %s: state %u is past the last handled (%u)\n", routine, state, last);
    exit(1);
}

/*
 * @routine 0519:46A EnterHurtStateOnHit
 * WHAT IT DOES: Sends an object that is in one of its first four states and has taken a hit of 1 to 4 into state 5, the state
 * its handler table uses for being hurt.
 * WAITS: no.
 */
void item_enter_hurt_state_on_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0 || o->state >= HIT_LIMIT)
        return;
    if (o->hit_taken == 0 || o->hit_taken >= HIT_LIMIT)
        return;
    o->state = HURT_STATE;
}

/*
 * @routine 0519:74E SetBlinkFlash
 * WHAT IT DOES: Sets an object's flash attribute to $86 on alternate beats of the wave counter once its hit timer has reached
 * $18, and to 0 otherwise.
 * WAITS: no.
 */
void item_set_blink_flash(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->sprite_attr = 0;
    if (o->invuln_timer >= BLINK_FROM && (g.wave_counter & BLINK_BEAT) == 0)
        o->sprite_attr = BLINK_ATTRIBUTE;
}

/*
 * @routine 0519:72C AnimateKind88
 * WHAT IT DOES: For an object of kind $88 only: steps its animation list and keeps the frame it shows in ITEM_FRAME.
 * WAITS: no.
 */
void item_animate_kind_88(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->kind != KIND_88)
        return;
    object_play_list(slot, item_list(ITEM_LIST_KIND88));
    ITEM_FRAME(o) = o->frame;
}

/*
 * @routine 0519:482 InitObjectFromRecord
 * WHAT IT DOES: Starts a newly placed object: loads its record, copies slot 0's flip bits, sets its hitbox half sizes and
 * its frame (ITEM_FRAME) to 4 and its timer to $60.
 * WAITS: no.
 */
bool item_init_from_record(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool flag = object_load_record(slot);

    o->sprite_flip = g.objects[0].sprite_flip;
    o->hitbox_half_w = 4;
    o->hitbox_half_h = 4;
    ITEM_FRAME(o) = 4;
    ITEM_TIMER(o) = 0x60;
    return flag;
}

/* The second half of FallAndBounce (from $A4D6), which 0519:519 also uses: the X speed is the cosine of the object's angle (the
   high byte of item_angle), its Y speed $0080, and the angle turns on by $0280. */
static void bounce_from_angle(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->vx = scale_by_cosine((uint8_t)step_whole((int16_t)item_angle(o)), 256u);
    o->vy = 0x0080;
    item_set_angle(o, (uint16_t)(item_angle(o) + 0x0280u));
}

/*
 * @routine 0519:4BD FallAndBounce
 * WHAT IT DOES: Moves an object by its velocity and asks the floor under it; on floor the object enters its next state. Unless
 * the ground is deadly, the object's X speed is set from its angle and its Y speed to $80, and its angle is turned on.
 * WAITS: no.
 */
void item_fall_and_bounce(unsigned slot)
{
    uint8_t answer;

    object_apply_velocity(slot);
    answer = object_probe_terrain(PROBE_FLOOR, slot, PROBE_HEIGHT_FIRST, PROBE_LOOK_PLAIN);
    if (answer & PROBE_FLOOR)
        g.objects[slot].state++;
    if ((answer & PROBE_SPIKES) == 0)
        bounce_from_angle(slot);
}

/*
 * @routine 0519:519 FallUntilFloor
 * WHAT IT DOES: One frame of an object that drops until it finds floor. Only on the first screen down (pixel Y under $100) it asks
 * the floor: deadly ground ends the frame by moving it down by its Y speed; when there is no floor it moves on both axes and
 * bounces off by its angle.
 * WAITS: no.
 */
static void fall_until_floor(unsigned slot)
{
    uint8_t answer;

    if (object_px_y(&g.objects[slot]) >= 0x100)
        return;
    answer = object_probe_terrain(PROBE_FLOOR, slot, PROBE_HEIGHT_FIRST, PROBE_LOOK_PLAIN);
    if (answer & PROBE_SPIKES) {
        object_apply_velocity_y(slot);
        return;
    }
    if (answer & PROBE_FLOOR)
        return;
    object_apply_velocity(slot);
    bounce_from_angle(slot);
}

/*
 * @routine 0519:508 FallThenWait
 * WHAT IT DOES: A falling object's wait: it falls as FallUntilFloor does and counts its timer down; at zero the timer becomes
 * $40 and the object moves on one state.
 * WAITS: no.
 */
void item_fall_then_wait(unsigned slot)
{
    Object *o = &g.objects[slot];

    fall_until_floor(slot);
    if (--ITEM_TIMER(o) != 0)
        return;
    ITEM_TIMER(o) = 0x40;
    o->state++;
}

/* The flicker an object shows while its timer runs out: frame 0, and ITEM_FRAME on the beats where bit 1 of the timer is set. */
static void flicker(Object *o)
{
    o->frame = 0;
    if (ITEM_TIMER(o) & FLICKER_BIT)
        o->frame = ITEM_FRAME(o);
}

/*
 * @routine 0519:53A FallThenClear
 * WHAT IT DOES: A falling object that goes away: it falls as FallUntilFloor does and counts its timer down; at zero the object
 * is cleared. Until then its frame is 0, and it shows ITEM_FRAME on the beats where bit 1 of the timer is set.
 * WAITS: no.
 */
void item_fall_then_clear(unsigned slot)
{
    Object *o = &g.objects[slot];

    fall_until_floor(slot);
    if (--ITEM_TIMER(o) == 0) {
        object_clear(slot);
        return;
    }
    flicker(o);
}

/*
 * @routine 0519:49E ClearOnLanding
 * WHAT IT DOES: One frame of an object that falls away: while it is not rising (its Y speed's top bit clear) it asks the floor at
 * a probe height of 2 and, if there is floor, clears itself. Otherwise it takes its frame from ITEM_FRAME and moves on one state.
 * WAITS: no.
 */
void item_clear_on_landing(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->vy >= 0 &&
        (object_probe_terrain(PROBE_FLOOR, slot, PROBE_HEIGHT_CLEAR, PROBE_LOOK_PLAIN) & PROBE_FLOOR) != 0) {
        object_clear(slot);
        return;
    }
    o->frame = ITEM_FRAME(o);
    o->state++;
}

/*
 * @routine 0519:7BE SettleOnLanding
 * WHAT IT DOES: One frame of a thrown object that stops where it lands: when it lands its timer is set to $F0 and it enters its
 * next state.
 * WAITS: no.
 */
void item_settle_on_landing(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((object_stop_on_landing(slot, PROBE_HEIGHT_FIRST, true, false) & PROBE_FLOOR) == 0)
        return;
    ITEM_TIMER(o) = 0xF0;
    o->state++;
}

/* The start two waiting handlers share: on the first screen row the object is asked to land. */
static void land_if_on_row(unsigned slot)
{
    if (object_px_y(&g.objects[slot]) < 0x100)
        object_stop_on_landing(slot, PROBE_HEIGHT_FIRST, true, false);
}

/*
 * @routine 0519:7CE LandThenWait
 * WHAT IT DOES: A thrown object on the first screen row is asked to land; its timer counts down and at zero becomes $50 while
 * the object enters its next state.
 * WAITS: no.
 */
void item_land_then_wait(unsigned slot)
{
    Object *o = &g.objects[slot];

    land_if_on_row(slot);
    if (--ITEM_TIMER(o) != 0)
        return;
    ITEM_TIMER(o) = 0x50;
    o->state++;
}

/*
 * @routine 0519:7E6 LandThenClear
 * WHAT IT DOES: As LandThenWait, but at zero the object is cleared; until then its frame is 0, and it shows ITEM_FRAME on the beats
 * where bit 1 of the timer is set.
 * WAITS: no.
 */
void item_land_then_clear(unsigned slot)
{
    Object *o = &g.objects[slot];

    land_if_on_row(slot);
    if (--ITEM_TIMER(o) == 0) {
        object_clear(slot);
        return;
    }
    flicker(o);
}

/*
 * @routine 0519:764 StartKindFromCharacter
 * WHAT IT DOES: Starts an object whose kind is a pair: a kind $93 with extra_life_taken set becomes kind $84, and an object whose
 * kind is the one the table gives for item_in_hand becomes $84; then the record is loaded, slot 0's flip bits are copied, and
 * ITEM_FRAME is set from a table (a row of two bytes by the kind less $84, the second for the other character).
 * WAITS: no.
 */
void item_start_kind_from_character(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned row;

    if (o->kind == KIND_93 && g.extra_life_taken != 0)
        o->kind = KIND_84;
    if (item_change_kind(g.item_in_hand) == o->kind)
        o->kind = KIND_84;
    object_load_record(slot);
    o->sprite_flip = g.objects[0].sprite_flip;
    row = (uint8_t)((uint8_t)(o->kind - KIND_84) << 1);
    ITEM_FRAME(o) = item_frame_by_character((uint8_t)(row + g.character));
}

/*
 * @routine 0519:5EF ChangeKindFromTable
 * WHAT IT DOES: An object changes into another kind: sound $0B plays, the item in hand counts as unused, item_in_hand takes a
 * byte of a table by the kind less $80 (its old value indexes the table of new kinds). A zero there clears the object.
 * Otherwise the object takes the new kind and state 0 with $60 frames before it can be hit again, is put at the player's place, moved 8 up, and thrown
 * up at $FEC0 and sideways by a speed picked by the player's facing.
 * WAITS: no.
 */
void item_change_kind_from_table(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t old = g.item_in_hand;
    uint8_t next;

    sound_play(KIND_CHANGE_SOUND);
    g.item_first_use = 1;
    g.item_in_hand = item_change_field((uint8_t)(o->kind - 0x80u));
    next = item_change_kind(old);
    if (next == 0) {
        object_clear(slot);
        return;
    }
    o->kind = next;
    o->state = 0;
    o->invuln_timer = 0x60;             /* STA $3A90,X (0519:618): frames before the thrown-off item can be taken again */
    object_copy_place(0, slot);
    object_set_px_y(o, (uint16_t)(object_px_y(o) - 8u));
    o->vy = (int16_t)0xFEC0;
    o->vx = item_change_throw(g.objects[0].facing_left);     /* the sideways speed by the player's facing, a whole speed */
}

/*
 * @routine 0519:58D CollectHearts
 * WHAT IT DOES: A heart item taken: plays the sound a table names for its kind less $83, adds the hearts the table gives
 * (decimal, at most 99), blends the stage's rows and clears the item.
 * WAITS: no.
 */
void item_collect_hearts(unsigned slot)
{
    unsigned index = (uint8_t)(g.objects[slot].kind - 0x83u);
    unsigned hearts;

    sound_play(item_heart_sound(index));
    hearts = g.hearts + item_heart_add(index);
    g.hearts = (uint8_t)(hearts > HEARTS_MOST ? HEARTS_MOST : hearts);
    score_add_blend();
    object_clear(slot);
}

/*
 * @routine 0519:5B4 CollectScoreItem
 * @routine 0259:5DA StageObjectBecomeScore (its last part: the marker's value, kind $9F, state 0)
 * WHAT IT DOES: A score item taken: plays sound $0B, adds the points a table gives for its kind less $85 (decimal, two bytes,
 * at most 9999) to the score being added, blends the stage's rows, and the item turns into a score marker (kind $9F) in state 0
 * that waits the table index as its timer.
 * WAITS: no.
 */
void item_collect_score(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned index = (uint8_t)(o->kind - 0x85u);

    sound_play(KIND_CHANGE_SOUND);
    /* the sum is held at 9999 (the original's carry out of the second byte set both to $99) */
    g.score_add = (uint16_t)(g.score_add + item_score_add(index));
    if (g.score_add > 9999u)
        g.score_add = 9999u;
    score_add_blend();
    MARKER_VALUE(o) = (uint8_t)index;
    o->kind = KIND_SCORE_MARKER;
    o->state = 0;
}

/*
 * @routine 051A:1A8 StartScorePickup
 * WHAT IT DOES: A score marker's start: loads the record, clears its facing and adds the score a table gives for its timer (two
 * BCD bytes); past the score's mark the player gets an extra life. Its frame comes from a table by the timer, MARKER_COUNT is $18 and
 * its Y speed $FE00.
 * WAITS: no.
 */
void item_start_score_pickup(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned entry;

    object_load_record(slot);
    o->facing_left = 0;
    /* the table's word by the timer (the original indexed it at twice the timer, in a byte) */
    /* the original indexes the word table at twice the value in a byte (reference StartScorePickup, `r.y = (uint8_t)(r.third << 1)`),
       so a value of 128 or more reads the entry 128 less */
    entry = MARKER_VALUE(o) >= PICKUP_SCORES ? MARKER_VALUE(o) - PICKUP_SCORES : MARKER_VALUE(o);
    if (score_add_points(item_pickup_score(entry)))
        give_extra_life();
    o->frame = item_pickup_frame(MARKER_VALUE(o));
    MARKER_COUNT(o) = 0x18;
    o->vy = (int16_t)0xFE00;
}

/*
 * @routine 051A:180 DropOffScreen
 * WHAT IT DOES: A thrown object's frame: when it is below the first screen (pixel Y from $100 to $7FFF) it is
 * cleared; otherwise gravity takes its speed up and it moves by its velocity.
 * WAITS: no.
 */
void item_drop_off_screen(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_px_y_signed(o) >= 0x100) {
        object_clear(slot);
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 051A:12E StartThrownItem
 * WHAT IT DOES: A thrown item: from state 0 it loads its record, takes its frame from a table by its timer and its speeds from a
 * four byte row of a table picked by THROWN_ROW; in any other state it goes on as DropOffScreen.
 * WAITS: no.
 */
void item_start_thrown(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned row;

    if (o->state != 0) {
        item_drop_off_screen(slot);
        return;
    }
    object_load_record(slot);
    o->frame = item_thrown_frame(THROWN_NUMBER(o));
    /* the original's row of four bytes is `row << 2` in a byte: a row of 64 or more reads the row 64 less */
    row = THROWN_ROW(o);
    if (row >= THROWN_ROWS)
        row -= THROWN_ROWS;
    o->vx = item_thrown_vx(row);
    o->vy = item_thrown_vy(row);
}

/*
 * @routine 051A:1EB FallThenState
 * WHAT IT DOES: Moves an object down by its Y speed; MARKER_COUNT counts down and at zero becomes $10 while the object moves on one
 * state.
 * WAITS: no.
 */
void item_fall_then_state(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity_y(slot);
    if (--MARKER_COUNT(o) != 0)
        return;
    MARKER_COUNT(o) = 0x10;
    o->state++;
}

/*
 * @routine 051A:1FC ClearWhenCountEnds
 * WHAT IT DOES: MARKER_COUNT counts down; at zero the object is cleared.
 * WAITS: no.
 */
void item_clear_when_count_ends(unsigned slot)
{
    if (--MARKER_COUNT(&g.objects[slot]) == 0)
        object_clear(slot);
}

/*
 * @routine 0519:329 StepReleaseOnHit
 * WHAT IT DOES: An object that waits to be hit (a candle). It starts from its record; each frame after, it steps its animation
 * list; once it has taken a hit of 5 or more it records its event, takes its next kind (its start argument) and a timer of
 * $10, goes back to state 0, and starts an object of kind $9B at its place in the first free slot from $50 to $53.
 * WAITS: no.
 */
void item_step_release_on_hit(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found;

    if (o->state == 0) {
        object_load_record(slot);
        o->frame = 1;
        return;
    }
    object_play_list(slot, item_list(ITEM_LIST_RELEASE));
    if (o->hit_taken < HIT_LIMIT)
        return;
    record_object_event(slot);
    o->kind = o->start_arg;
    o->invuln_timer = 0x10;
    o->state = 0;
    found = object_find_free(FIRST_RELEASE_SLOT, END_RELEASE_SLOT);
    if (found >= 0)
        object_start_at_place(KIND_RELEASED, slot, (unsigned)found);
}

/*
 * @routine 0519:703 RunObjectState
 * WHAT IT DOES: One frame of a common object: animates kind $88, takes a pending hit, blinks, then runs the handler of the
 * object's state. `effect` is the stage's own handler of the object's last state (an item taken: it differs by stage).
 * WAITS: no.
 */
void item_run_state(unsigned slot, ItemHandler effect, ItemHandler last)
{
    item_animate_kind_88(slot);
    item_enter_hurt_state_on_hit(slot);
    item_set_blink_flash(slot);
    switch (g.objects[slot].state) {
    case 0: item_start_kind_from_character(slot); break;
    case 1: item_clear_on_landing(slot); break;
    case 2: item_settle_on_landing(slot); break;
    case 3: item_land_then_wait(slot); break;
    case 4: item_land_then_clear(slot); break;
    case 5: if (effect) effect(slot); break;
    case 6: if (last) last(slot); break;
    default: item_state_stop("item_run_state", g.objects[slot].state, 6); break;
    }
}

/*
 * @routine 0519:449 HurtCheckThenJumpByState
 * WHAT IT DOES: Sends a hit object into its hurt state (EnterHurtStateOnHit), then runs the handler of the object's state: the
 * states of a thing that drops from an enemy: its start from the record, falling until it lands, bouncing, waiting, flickering
 * away; the last (state 5) is the stage's effect of the kind.
 * WAITS: no.
 */
void item_hurt_check_then_jump_by_state(unsigned slot, ItemHandler effect)
{
    item_enter_hurt_state_on_hit(slot);
    switch (g.objects[slot].state) {
    case 0: item_init_from_record(slot); break;
    case 1: item_clear_on_landing(slot); break;
    case 2: item_fall_and_bounce(slot); break;
    case 3: item_fall_then_wait(slot); break;
    case 4: item_fall_then_clear(slot); break;
    case 5: if (effect) effect(slot); break;
    default: item_state_stop("item_hurt_check_then_jump_by_state", g.objects[slot].state, 5); break;
    }
}

/*
 * @routine 051A:190 JumpByStateTable051A190
 * WHAT IT DOES: The score marker (kind $9F, the points an item gave): in state 0 it starts (StartScorePickup), in state 1 it
 * rises and slows (FallThenState), in state 2 its count runs out and it goes (ClearWhenCountEnds).
 * WAITS: no.
 */
void item_score_marker(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: item_start_score_pickup(slot); break;
    case 1: item_fall_then_state(slot); break;
    case 2: item_clear_when_count_ends(slot); break;
    default: item_state_stop("item_score_marker", g.objects[slot].state, 2); break;
    }
}
