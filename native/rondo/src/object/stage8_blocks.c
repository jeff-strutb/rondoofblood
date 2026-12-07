/*
 * stage8_blocks.c: stage 8's blocks, switches and riders (the record's stage08_calls_c.c and leaf_c.c, sectors 0D5C, 0D5D and
 * 0D60): the grower (kind $2D), the rider on another object (kind $2E), the three sinking switch blocks (kind $2F), the switch the
 * player presses by standing on it (kind $30), the block that moves once an event is marked (kind $31), the block that slides in
 * and can be struck to ride with the player or fall (kind $32), and the block that stands once an event is marked (kind $35).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8_tables.h"
#include "object/object_own.h"
#include "object/stage8.h"
#include "player/player.h"
#include "system/progress.h"

#define SPRITE_SET_STAGE 6
#define SOUND_PRESSED 0xC5

/* The own state of a block that moves to a Y (kinds $2F and $30). */
typedef OBJECT_OWN_VIEW {
    uint16_t rest;                      /* the Y pixel it sinks to */
    int8_t travel;                      /* the switch's frames of sinking left, below 0 when they are done */
} SinkingBlock;
OBJECT_OWN_FITS(SinkingBlock);

/* The own state of a block that moves for a count of frames (kinds $31 and $32). */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;
    uint8_t ride_dx, ride_dy;           /* the slider's offset from the player as it rides with him (pixel low bytes; the original
                                           kept them in its speeds' low bytes, which riding does not move it by) */
} MovingBlock;
OBJECT_OWN_FITS(MovingBlock);

/* The event block's own state (kind $35). */
typedef OBJECT_OWN_VIEW {
    uint8_t let_go;                     /* stepped on once its event is marked */
} EventBlock;
OBJECT_OWN_FITS(EventBlock);

static SinkingBlock *sinking(Object *o) { return OBJECT_OWN(SinkingBlock, o); }
static MovingBlock *moving(Object *o) { return OBJECT_OWN(MovingBlock, o); }

/* Kinds $2F and $30 are placed only by stage 8's stream, at Y $98, $A8, $B8 or $D0 on screen 0 with no fraction (sections 13, 14,
   15 and 18, camera mode 0: no Y scroll), and move only by these steps, at most 8 pixels below where they were placed: the pixel
   never wraps its low byte, so the original's low-byte steps (INC8/DEC8 of y_lo) are whole-pixel steps. */
static void step_y(Object *o, int pixels)
{
    o->y = (uint32_t)(o->y + (uint32_t)(int32_t)(pixels * 0x100)) & OBJ_POS_MASK;
}

/* True when none of the first three columns under the player read anything (he stands on the object, not the ground). */
static bool player_on_nothing_else(void)
{
    return (g.column_hit[0] | g.column_hit[1] | g.column_hit[2]) == 0;
}

/* ---- the grower, kind $2D ---- */

/*
 * @routine 0D5D:1A5 AnimateWithHeightByFrame0D5D
 * WHAT IT DOES: Kind $2D. In state 0 loads its record; plays its list and takes the hit box half height of its frame.
 */
void stage8_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0)
        (void)object_load_record(slot);
    (void)object_play_list(slot, stage8_grower_list());
    o->hitbox_half_h = stage8_grower_half_height(o->frame);
}

/* ---- the rider, kind $2E ---- */

#define RIDER_FIRST_OWNER 11            /* the slot whose X speed it first faces by (Y as the record's load leaves it) */
#define RIDER_HEIGHT 0x17               /* it sits this far above its owner */
#define KIND_CART 0xC5
#define KIND_CARRIER 0xBF
#define CART_STOPPED 2
#define LOOP_HELD_FAR 0x02u             /* loop_flags: not cleared far off screen */
#define REACTION_ITEM_MASK 0xE3u        /* hit_reaction without its item bits */
#define REACTION_ITEM 0x08u

/* Faces left when the owner's X speed is negative. */
static void face_as_moving(Object *o, unsigned owner)
{
    o->facing_left = g.objects[owner].vx < 0 ? 1 : 0;
}

/*
 * @routine 0D60:138 RideAboveOwner0D60
 * WHAT IT DOES: Kind $2E. In state 0 loads its record with frame 0, held far off screen with a negative start argument, and item 2
 * in its hit reaction. Then plays its list and rides the object its starter named: on a cart (kind $C5) $17 above its place, facing the way
 * it moves unless the cart is stopped; on a carrier (kind $BF) $17 above its place plus its hit box's offsets; on anything else it
 * goes.
 */
void stage8_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned owner;
    const Object *w;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = 0;
        if (o->start_arg & 0x80u)
            o->loop_flags |= LOOP_HELD_FAR;
        o->hit_reaction = (uint8_t)((o->hit_reaction & REACTION_ITEM_MASK) | REACTION_ITEM);
        face_as_moving(o, RIDER_FIRST_OWNER);
        return;
    }
    (void)object_play_list(slot, stage8_rider_list());
    owner = OBJECT_OWN(Stage8Rider, o)->owner;
    if (owner >= OBJECT_SLOTS)
        stage8_stop("kind $2E (RideAboveOwner0D60)", "owner slot", owner, OBJECT_SLOTS);
    w = &g.objects[owner];
    if (w->kind == KIND_CART) {
        object_set_px_x(o, object_px_x(w));
        object_set_px_y(o, (uint16_t)(object_px_y(w) - RIDER_HEIGHT));
        if (w->state == CART_STOPPED)
            return;
        face_as_moving(o, owner);
        return;
    }
    if (w->kind != KIND_CARRIER) {
        object_clear(slot);
        return;
    }
    object_set_px_x(o, (uint16_t)(object_px_x(w) + w->hitbox_dx));
    object_set_px_y(o, (uint16_t)(object_px_y(w) + w->hitbox_dy - RIDER_HEIGHT));
}

/* ---- the sinking switch blocks, kind $2F ---- */

#define SINK_DEPTH 8
#define SINK_FRAME 0x0C
#define SINK_WIDTH 0x12
#define SINK_HEIGHT 0x15
#define SINK_FIRST_SLOT 0x33            /* the three blocks lie in slots $33 to $35 */
#define SINK_LAST_SLOT 0x35
#define SINK_MIDDLE_SLOT 0x34
#define SINK_DOWN 2                     /* the state of a block sunk and waiting */
#define PASSED_FIRST_SLOT 0x10          /* the last block passes the sunk one's start argument to the objects here on */
#define PASSED_END_SLOT 0x1B

/*
 * @routine 0D5D:2A6 PassRecordFromState2_0D5D
 * WHAT IT DOES: For the last block (slot $35) with a start argument: the start argument of the first of the three that is down goes
 * to the objects in the slots from $10 up to $1A, stopping at an empty one.
 */
static void pass_record(unsigned slot)
{
    unsigned source;
    uint8_t record;

    if (slot != SINK_LAST_SLOT || g.objects[slot].start_arg == 0)
        return;
    for (source = SINK_FIRST_SLOT; g.objects[source].state != SINK_DOWN; source++) {
        if (source == SINK_LAST_SLOT)
            return;
    }
    record = g.objects[source].start_arg;
    for (unsigned target = PASSED_FIRST_SLOT; target != PASSED_END_SLOT; target++) {
        if (g.objects[target].kind == 0)
            return;
        g.objects[target].start_arg = record;
    }
}

/*
 * @routine 0D5D:27F OthersInState2_0D5D
 * WHAT IT DOES: Whether another of the three blocks is down.
 */
static bool another_down(unsigned slot)
{
    if (slot == SINK_MIDDLE_SLOT)
        return g.objects[SINK_FIRST_SLOT].state == SINK_DOWN || g.objects[SINK_LAST_SLOT].state == SINK_DOWN;
    if ((slot == SINK_FIRST_SLOT ? g.objects[SINK_LAST_SLOT].state : g.objects[SINK_FIRST_SLOT].state) == SINK_DOWN)
        return true;
    return g.objects[SINK_MIDDLE_SLOT].state == SINK_DOWN;
}

/* Passes the record on and is a block $12 wide and $15 high; true when the player stands on it. */
static bool sink_block(unsigned slot)
{
    pass_record(slot);
    return object_contact_with_player(slot, SINK_WIDTH, SINK_HEIGHT);
}

/*
 * @routine 0D5D:1FA StartOrSinkBlock0D5D
 * @routine 0D5D:208 StartFrameC0D5D
 * @routine 0D5D:1DB StepWhenStoodOn0D5D
 * @routine 0D5D:213 SinkWhenStoodOn0D5D
 * @routine 0D5D:216 SinkWhenStoodOn0D5D
 * WHAT IT DOES: Kind $2F. In state 0 keeps its Y plus 8 and loads its record with sprite set 6 and frame $0C. In state 1, once the
 * player stands on it alone, it sinks a pixel a frame to that Y, with a sound; then one with start argument 0 records its event
 * and goes, and another is down (state 2) until another of the three is down too, when it rises a pixel a frame back and waits
 * again. It is a block the player can stand on.
 */
void stage8_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        sinking(o)->rest = (uint16_t)(object_px_y(o) + SINK_DEPTH);
        (void)object_load_record(slot);
        o->sprite_set = SPRITE_SET_STAGE;
        o->frame = SINK_FRAME;
        break;
    case 1:
        if (o->substate == 0) {
            if (sink_block(slot) && player_on_nothing_else())
                o->substate++;
            break;
        }
        (void)sink_block(slot);
        step_y(o, 1);
        if (object_px_y(o) != sinking(o)->rest)
            break;
        sound_play(SOUND_PRESSED);
        if (o->start_arg == 0) {
            (void)record_object_event(slot);
            object_clear(slot);
            break;
        }
        o->state++;
        break;
    case SINK_DOWN:
        if (another_down(slot))
            o->state++;
        pass_record(slot);
        break;
    default:                            /* every state after 2 rises: SinkWhenStoodOn0D5D stage08_calls_c.c:2362-2373 */
        (void)sink_block(slot);
        step_y(o, -1);
        if ((uint16_t)(object_px_y(o) + SINK_DEPTH) == sinking(o)->rest) {
            o->state = 1;
            o->substate = 0;
        }
        break;
    }
}

/* ---- the switch, kind $30 ---- */

#define SWITCH_DEPTH 8
#define SWITCH_FRAME 0x34
#define SWITCH_WIDTH 0x18
#define SWITCH_HEIGHT 0x15

/*
 * @routine 0D5D:320 SwitchPressedByStanding0D5D
 * WHAT IT DOES: Kind $30, a block $18 wide and $15 high. In state 0 loads its record with sprite set 6 and frame $34, already pressed
 * (down 8, state 3) when its event (its event number plus 1) is marked. In state 1 is pressed once the player stands on it alone. In
 * state 2 sinks a pixel a frame for nine frames, then wakes the object its start argument names (its state on), sounds and marks its
 * event.
 */
void stage8_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t other;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        sinking(o)->rest = (uint16_t)(object_px_y(o) + SWITCH_DEPTH);
        o->sprite_set = SPRITE_SET_STAGE;
        o->frame = SWITCH_FRAME;
        sinking(o)->travel = SWITCH_DEPTH;
        if (event_recorded((uint8_t)(o->event_id + 1u))) {
            object_set_px_y(o, sinking(o)->rest);
            o->state += 2;
        }
        break;
    case 1:
        if (object_contact_with_player(slot, SWITCH_WIDTH, SWITCH_HEIGHT) && player_on_nothing_else())
            o->state++;
        break;
    case 2:
        if (--sinking(o)->travel >= 0) {
            step_y(o, 1);
            (void)object_contact_with_player(slot, SWITCH_WIDTH, SWITCH_HEIGHT);
            break;
        }
        other = o->start_arg;
        if (other >= OBJECT_SLOTS)
            stage8_stop("kind $30 (SwitchPressedByStanding0D5D)", "slot", other, OBJECT_SLOTS);
        if (other != 0)
            g.objects[other].state++;
        o->state++;
        sound_play(SOUND_PRESSED);
        record_event((uint8_t)(o->event_id + 1u));
        break;
    default:                            /* state 3 and later: nothing, `if (state != 2) return` stage08_calls_c.c:2480 */
        break;
    }
}

/* ---- the block that moves on an event, kind $31 ---- */

#define MOVER_HITBOX_DX 0x14
#define MOVER_SPEED 0x0200
#define MOVER_FRAMES_FIRST 0x28
#define MOVER_WIDTH 0x18
#define MOVER_HEIGHT 0x26

/*
 * @routine 0D5D:191 StandOnBlock0D5D
 * WHAT IT DOES: Lets the player stand on it as a block $18 wide and $26 high, tested with its hit box's X offset at 0 and then put
 * back to $14.
 */
static void stand_on_mover(unsigned slot, Object *o)
{
    o->hitbox_dx = 0;
    (void)object_contact_with_player(slot, MOVER_WIDTH, MOVER_HEIGHT);
    o->hitbox_dx = MOVER_HITBOX_DX;
}

/*
 * @routine 0D5D:159 MoveOnEventThenStand0D5D
 * @routine 0D5D:182 MoveForCountThenStep0D5D
 * @routine 0D5D:18D StepState0D5D
 * WHAT IT DOES: Kind $31. In state 0 loads its record with its hit box's X offset $14, X speed $2xx and $28 frames to move. In state
 * 1 goes on once the event its start argument names is marked; in state 2 moves its $28 frames and goes on. Unless it goes on that
 * frame, it is a block the player can stand on (so in state 3 and later too, as the original's MoveOnEventThenStand0D5D does).
 */
void stage8_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->hitbox_dx = MOVER_HITBOX_DX;
        o->vx = MOVER_SPEED;            /* the slot started empty: vx 0 before this */
        moving(o)->frames = MOVER_FRAMES_FIRST;
        return;
    case 1:
        if (event_recorded(o->start_arg)) {
            o->state++;
            return;
        }
        break;
    case 2:
        object_apply_velocity(slot);
        if (--moving(o)->frames == 0) {
            o->state++;
            return;
        }
        break;
    default:                            /* state 3 and later: only stood on, MoveForCountThenStep0D5D stage08_more_c.c:2136-2140 */
        break;
    }
    stand_on_mover(slot, o);
}

/* ---- the sliding block, kind $32 ---- */

#define SLIDER_HITBOX_DX (-0x08)
#define SLIDER_SPEED ((int16_t)0xFC00)
#define SLIDER_FRAMES_FIRST 0x35
#define SLIDER_WAKES_AT 0x25            /* the frames left when it wakes the object its start argument names */
#define SLIDER_STAYS 0x80u              /* a start argument with this bit does not fall at the end of its slide */
#define SLIDER_HITS_TO_FALL 3
#define SLIDER_RIDE_FRAMES 0x10
#define SLIDER_FALL_VX 0x0080
#define SLIDER_FALL_VY ((int16_t)0xFE00)
#define SLIDER_FALL_PULL 0x20
#define SOUND_SLIDE 0x06

enum { SLIDER_START, SLIDER_ASLEEP, SLIDER_WOKEN, SLIDER_SLIDE, SLIDER_FALL, SLIDER_RIDE };

/*
 * @routine 0D5D:145 WakeSlotInStartArg0D5D
 * WHAT IT DOES: Wakes the object its start argument's low seven bits name, from state 1 to 2.
 */
static void wake_named(const Object *o)
{
    unsigned other = o->start_arg & 0x7Fu;

    if (other >= OBJECT_SLOTS)
        stage8_stop("kind $32 (WakeSlotInStartArg0D5D)", "slot", other, OBJECT_SLOTS);

    if (other != 0 && g.objects[other].state == SLIDER_ASLEEP)
        g.objects[other].state = SLIDER_WOKEN;
}

/* Wakes the named object and falls: X speed $80, Y speed's high byte $FE, the next state. */
static void slide_fall(Object *o)
{
    wake_named(o);
    o->vx = SLIDER_FALL_VX;
    o->vy = SLIDER_FALL_VY;             /* nothing writes its vy before its fall: 0 */
    o->state++;
}

/*
 * @routine 0D5D:084 SlideInThenRideOrFall0D5D
 * WHAT IT DOES: Kind $32. In state 0 loads its record with its hit box's X offset -8, X speed -$4xx and $35 frames to slide; it
 * sleeps until woken. Woken, it sounds and records its event. Sliding: unstruck, it moves along X; at $25 frames left it wakes the
 * object its start argument names (its state on), and at the end falls unless its start argument is negative. Struck three times
 * or more it falls; struck less, it keeps its offset from the player (low bytes) and rides with him $10 frames, waking the named
 * object. Falling, gravity $20 a frame.
 */
void stage8_kind_32(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[PLAYER_SLOT];
    unsigned other;

    switch (o->state) {
    case SLIDER_START:
        (void)object_load_record(slot);
        o->hitbox_dx = SLIDER_HITBOX_DX;
        o->vx = SLIDER_SPEED;           /* the slot started empty: vx 0 before this */
        moving(o)->frames = SLIDER_FRAMES_FIRST;
        break;
    case SLIDER_ASLEEP:
        break;
    case SLIDER_WOKEN:
        sound_play(SOUND_SLIDE);
        (void)record_object_event(slot);
        o->state++;
        break;
    case SLIDER_SLIDE:
        if (o->hit_taken == 0) {
            object_apply_velocity_x(slot);
            if (--moving(o)->frames == 0) {
                if ((o->start_arg & SLIDER_STAYS) == 0)
                    slide_fall(o);
                break;
            }
            if (moving(o)->frames != SLIDER_WAKES_AT)
                break;
            other = o->start_arg & 0x7Fu;
            if (other >= OBJECT_SLOTS)
                stage8_stop("kind $32 (SlideInThenRideOrFall0D5D)", "slot", other, OBJECT_SLOTS);
            if (other != 0)
                g.objects[other].state++;
            break;
        }
        if (o->hit_taken >= SLIDER_HITS_TO_FALL) {
            slide_fall(o);
            break;
        }
        moving(o)->ride_dx = (uint8_t)((uint8_t)object_px_x(o) - (uint8_t)object_px_x(player));
        moving(o)->ride_dy = (uint8_t)((uint8_t)object_px_y(o) - (uint8_t)object_px_y(player));
        moving(o)->frames = SLIDER_RIDE_FRAMES;
        wake_named(o);
        o->state += 2;
        break;
    case SLIDER_FALL:
        o->vy = (int16_t)(o->vy + SLIDER_FALL_PULL);
        object_apply_velocity(slot);
        break;
    default:                            /* state 5 and later ride: SlideInThenRideOrFall0D5D stage08_calls_c.c:2073-2083 */
        if (--moving(o)->frames == 0) {
            object_clear(slot);
            break;
        }
        object_set_px_x_in_screen(o, (uint8_t)((uint8_t)object_px_x(player) + moving(o)->ride_dx));
        object_set_px_y_in_screen(o, (uint8_t)((uint8_t)object_px_y(player) + moving(o)->ride_dy));
        break;    }
}

/* ---- the block that stands on an event, kind $35 ---- */

#define EVENT_BLOCK_HITBOX_DY 0x10
#define EVENT_BLOCK_WIDTH 0x18
#define EVENT_BLOCK_HEIGHT 0x16

bool stage8_event_block_let_go(const Object *block)
{
    return ((const EventBlock *)block->own)->let_go != 0;
}

/*
 * @routine 0D5C:78C SwitchBlockByEvent0D5C
 * WHAT IT DOES: Kind $35. In state 0 loads its record with its hit box's Y offset $10. In state 1, once the event its start argument
 * names is marked, lets go (the planks under it read this) and goes on a state. From state 1 on it is a block the player can stand
 * on, $18 wide and $16 high.
 */
void stage8_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->hitbox_dy = EVENT_BLOCK_HITBOX_DY;
        return;
    }
    if (o->state == 1 && event_recorded(o->start_arg)) {
        OBJECT_OWN(EventBlock, o)->let_go++;
        o->state++;
    }
    (void)object_contact_with_player(slot, EVENT_BLOCK_WIDTH, EVENT_BLOCK_HEIGHT);
}
