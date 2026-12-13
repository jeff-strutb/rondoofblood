/*
 * stage7_blocks.c: zStage 7's blocks and hangings (the record's stage07_calls_c.c and stage07_more_c.c, sector 0BFB): the block
 * the player shoves to the screen's edge (kind $26), the sprite that carries the player down (kind $27), the pair that breaks
 * together (kind $28), the tiles drawn once (kind $29), the guard that falls when beaten (kind $2A) and the pair swung by a sine
 * (kind $2B).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage7_tables.h"
#include "math/math.h"
#include "object/contact.h"
#include "object/stage2.h"
#include "object/stage7.h"
#include "player/player.h"
#include "system/progress.h"
#include "system/fault.h"
#include "system/tile_script.h"

#define HIT_DAMAGING 5                  /* a hit taken of this or more is a damaging one; 1 to 4 a light one */

/* ---- kind $26: the shoved block ---- */

#define SHOVE_WIDTH 0x0E
#define SHOVE_HEIGHT 0x26
#define SHOVE_EDGE 0x01FCu              /* the screen X (the scroll's and the block's) the block is shoved to */
#define SOUND_SHOVED_HOME 0x3A
#define KIND_SHOVED_HOME 0xA7           /* what starts at the player's place once the block is home */
#define SHOVED_HOME_PLACE 0x41         /* where it starts: the place after the loose objects' */

/*
 * @routine 0BFB:1F1 ShoveToEdgeWhenHit0BFB
 * WHAT IT DOES: Tests the player's contact with the block; a light hit moves it by a speed by the side the player is on; when
 * its screen X reaches $1FC it sounds, records its event, starts kind $A7 in slot $41 at the player's place and goes on a state.
 */
static void shove_to_edge_when_hit(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t map_x;

    (void)object_contact_with_player(slot, SHOVE_WIDTH, SHOVE_HEIGHT);
    if (o->hit_taken == 0 || o->hit_taken >= HIT_DAMAGING)
        return;
    o->vx = stage7_shove_speed(object_left_of_player(slot));
    object_apply_velocity_x(slot);
    /* the block's level X from the scroll's: the sum of the two level positions, wrapping in sixteen bits */
    map_x = (uint16_t)(scroll_level_x(0) + object_px_x(o));
    if (map_x != SHOVE_EDGE)
        return;
    sound_play(SOUND_SHOVED_HOME);
    (void)record_object_event(slot);
    object_start_at_place(KIND_SHOVED_HOME, PLAYER_SLOT, SHOVED_HOME_PLACE);
    o->state++;
}

/*
 * @routine 0BFB:1D9 ShoveByState0BFB
 * WHAT IT DOES: Kind $26. State 0 loads the record; 1 shoves the block when hit; 2 does nothing.
 */
void stage7_kind_26(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: (void)object_load_record(slot); break;
    case 1: shove_to_edge_when_hit(slot); break;
    case 2: break;                      /* the table names a bare return for state 2 (the entry at $B24A is an RTS) */
    default: fault("stage7_kind_26", "state", g.objects[slot].state, 3); break;   /* the table at $B1EB has 3 entries */
    }
}

/* ---- kind $27: the sprite that carries the player down ---- */

#define CARRY_FRAMES 0xB8
#define CARRY_FLIP 0x80
#define CARRY_FALL_LOW 0x40             /* its Y speed's low byte: a quarter pixel a frame down */
#define CARRY_ENTRY 0x0B                /* the section entry and entrance the stage goes on with when the carry is done */
#define CARRY_ENTRANCE 1
#define CARRY_SUB_STEP 2
#define CARRY_PAD_FRAMES 0x10
#define CARRY_POSE 2

#include "object/stage7_blocks_own.h"   /* its own state's views: ShovedBlock, SwingingPair */

static ShovedBlock *shoved(Object *o) { return OBJECT_OWN(ShovedBlock, o); }

/*
 * @routine 0BFB:24F CarryPlayerSprite0BFB
 * WHAT IT DOES: Kind $27. In state 0 loads the record, takes the player's hit box off, flips the sprite and sets its frames and
 * its slow fall; then, a frame at a time, moves down wearing the player's sprite set, frame and facing while his own frame is
 * cleared and his pad held still; at the end the stage goes on at section entry $0B with entrance 1, sub-step 2.
 */
void stage7_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *player = the_player();

    if (o->state == 0) {
        (void)object_load_record(slot);
        player->hitbox_on = 0;
        o->sprite_flip = CARRY_FLIP;
        shoved(o)->carry_left = CARRY_FRAMES;
        o->vy = CARRY_FALL_LOW;   /* the slot was emptied when it started (vy 0): the whole speed is the low byte alone */
        return;
    }
    if (--shoved(o)->carry_left == 0) {
        g.section_entry = CARRY_ENTRY;
        g.entrance_kind = CARRY_ENTRANCE;
        g.sub_step = CARRY_SUB_STEP;
        player->frame = 0;
        return;
    }
    object_apply_velocity_y(slot);
    PLAYER_PAD_FORCE_FRAMES(player) = CARRY_PAD_FRAMES;
    g.start_pose = CARRY_POSE;
    PLAYER_PAD_FORCED(player) = 0;
    o->sprite_set = player->sprite_set;
    o->frame = player->frame;
    o->facing_left = player->facing_left;
    player->frame = 0;
}

/* ---- kind $28: the pair that breaks together ---- */

#define SOUND_BREAK 0x12
#define BREAK_BOX_DOWN 0x08
#define EVENT_PAIR_BROKEN 0x11

/*
 * @routine 0BFB:2C6 BreakWithNextSlot0BFB
 * WHAT IT DOES: On a damaging hit sounds, records the event of the object in the next slot, stops its fall and moves both on a
 * state; with a start argument also records event $11.
 */
static void break_with_next_slot(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned next_slot = slot + 1u;
    Object *next;

    if (next_slot >= OBJECT_SLOTS) {
        fault("break_with_next_slot", "slot", next_slot, OBJECT_SLOTS);
        return;
    }
    next = &g.objects[next_slot];
    if (o->hit_taken < HIT_DAMAGING)
        return;
    sound_play(SOUND_BREAK);
    (void)record_object_event(next_slot);
    next->vy = 0;
    next->state++;
    o->state++;
    if (o->start_arg != 0)
        record_event(EVENT_PAIR_BROKEN);
}

/*
 * @routine 0BFB:2A5 BreakPairByState0BFB
 * @routine 0BFB:2BD LoadRecordBoxDown08_0BFB
 * WHAT IT DOES: Kind $28. State 0 loads the record and puts its hit box 8 down; 1 breaks with the next slot on a damaging hit;
 * 2 does nothing.
 */
void stage7_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->hitbox_dy = BREAK_BOX_DOWN;
        break;
    case 1: break_with_next_slot(slot); break;
    case 2: break;                      /* the table names a bare return for state 2 (the entry at $B2ED is an RTS) */
    default: fault("stage7_kind_28", "state", o->state, 3); break;   /* the table at $B2B7 has 3 entries */
    }
}

/* ---- kind $29: tiles drawn once ---- */

#define TILES_ITEM 0x0B

/*
 * @routine 0BFA:3DE DrawTilesThenClear0BFA
 * WHAT IT DOES: Kind $29. Draws item $0B of tile script group 0 and removes the object.
 */
void stage7_kind_29(unsigned slot)
{
    draw_tile_script(&g.objects[slot], TILES_ITEM, 0);
    object_clear(slot);
}

/* ---- kind $2A: the guard that falls when beaten ---- */

#define GUARD_BOX_DOWN 0x4B
#define GUARD_UNTOUCHABLE 5
#define SOUND_FALLEN 0x4E
#define FALL_CLEAR_FROM_Y 0x0180u       /* it goes once its Y is from here to the end of the screen (Y $180 to $1FF) */
#define FALL_CLEAR_UNTIL_Y 0x0200u

/*
 * @routine 0BFB:321 FallThenClearLow0BFB
 * WHAT IT DOES: Falls and moves; once its Y reaches $180 it sounds (when the object in the slot before has a start argument) and
 * removes itself.
 */
static void fall_then_clear_low(unsigned slot)
{
    const Object *o = &g.objects[slot];

    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
    if (object_px_y(o) < FALL_CLEAR_FROM_Y || object_px_y(o) >= FALL_CLEAR_UNTIL_Y)
        return;
    if (slot - 1u >= OBJECT_SLOTS)
        fault("fall_then_clear_low", "slot", slot - 1u, OBJECT_SLOTS);     /* no slot before it: no sound, and it goes */
    else if (g.objects[slot - 1u].start_arg != 0)
        sound_play(SOUND_FALLEN);
    object_clear(slot);
}

/*
 * @routine 0BFB:2EE GuardThenFallByState0BFB
 * @routine 0BFB:306 LoadRecordBoxDown4B_0BFB
 * @routine 0BFB:30F SoundAndGuardOnHit0BFB
 * WHAT IT DOES: Kind $2A. State 0 loads the record and puts its hit box $4B down; 1, on a damaging hit, sounds and is untouchable
 * for 5 frames; 2 falls and goes when low.
 */
void stage7_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->hitbox_dy = GUARD_BOX_DOWN;
        break;
    case 1:
        if (o->hit_taken >= HIT_DAMAGING) {
            sound_play(SOUND_BREAK);
            o->invuln_timer = GUARD_UNTOUCHABLE;
        }
        break;
    case 2: fall_then_clear_low(slot); break;
    default: fault("stage7_kind_2a", "state", o->state, 3); break;   /* the table at $B300 has 3 entries */
    }
}

/* ---- kind $2B: the pair swung by a sine ---- */

static SwingingPair *swinging(Object *o) { return OBJECT_OWN(SwingingPair, o); }
#define SWING_FIRST_FRAME 0x0A
#define SWING_PHASE 0                   /* the entry of the step and scale tables the swing reads (nothing ever sets another) */
#define SWING_CARRIED_STATES 2          /* the object just before swings while it is below this state */

/* One object moved up by the swing's speed. */
static void swing_slot(unsigned slot, int16_t speed)
{
    g.objects[slot].vy = speed;
    object_negate_velocity_y(slot);
    object_apply_velocity_y(slot);
}

/*
 * @routine 0BFB:341 SwingSlotsBySine0BFB
 * WHAT IT DOES: Kind $2B. In state 0 loads the record; then steps its frame counter (frame $0A or $0B by its bit 4) and moves the
 * object two slots before it, and the one just before it while that is below state 2, up or down by the sine of its angle scaled
 * by its scale; the angle advances by its step.
 */
void stage7_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned before = slot - 1u;
    int16_t speed;

    if (before >= OBJECT_SLOTS) {
        fault("stage7_kind_2b", "slot", before, OBJECT_SLOTS);
        return;
    }
    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    swinging(o)->ticks = (uint8_t)(swinging(o)->ticks + stage7_swing_frame_step(SWING_PHASE));
    o->frame = (uint8_t)(((swinging(o)->ticks >> 4) & 1u) + SWING_FIRST_FRAME);
    speed = scale_by_sine(swinging(o)->angle, (uint16_t)(stage7_swing_scale(SWING_PHASE) << 8));
    if (slot - 2u >= OBJECT_SLOTS) {
        fault("stage7_kind_2b", "slot", slot - 2u, OBJECT_SLOTS);
        return;
    }
    swing_slot(slot - 2u, speed);
    if (g.objects[before].state < SWING_CARRIED_STATES)
        swing_slot(before, speed);
    swinging(o)->angle = (uint8_t)(swinging(o)->angle + stage7_swing_angle_step(SWING_PHASE));
}
