/*
 * stage7_opener.c: zStage 7's opening object (kind $2C, the record's stage07_more_c.c, stage07_calls_c.c and leaf_c.c, sector
 * 0BFB): it waits for the scroll to reach screen 3, rises, opens and starts three guards (kind $2D) that it holds around itself,
 * steers at the player, backs away when hit, opens fully once its guards are down, and when beaten falls dropping pieces and opens
 * the scroll on.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage7_tables.h"
#include "math/math.h"
#include "object/stage7.h"
#include "player/player.h"
#include "system/fault.h"
#include "system/progress.h"

#include "object/stage7_opener_own.h"   /* its own state's view: Opener */

static Opener *opener(Object *o) { return OBJECT_OWN(Opener, o); }

#define KIND_GUARD 0x2D
#define GUARD_SLOTS 3                   /* the guards lie in the three slots before it */
#define GUARD_FIRST_CHECKED 0x49        /* the slots the guards are counted down in */
#define GUARD_END_CHECKED 0x4C
#define GUARD_DOWN_STATE 2
#define STATE_STEER 4
#define STATE_BACK_AWAY 5
#define STATE_DEFEAT 6
#define HITS_TO_BACK_AWAY 2

#define OPEN_SCREEN 3                   /* the scroll screen at which it starts to rise */
#define RISE_SPEED (-0x60)
#define RISEN_SPEED (-0x100)
#define RISEN_SPRITES 4
#define RISEN_Y_LOW 0x4C
#define SOUND_OPEN 0x57
#define OPEN_HITBOX 2
#define OPEN_PACE 0x50
#define STEER_ABOVE (-0x20)             /* it steers at the point this far above the player */
#define STEER_TURN 1
#define STEER_SPEED_UP 2
#define STEER_FASTEST_LOW 0x80          /* the speed's fraction below which it speeds up */
#define BACK_AWAY_SPEED 0x0080
#define BACK_AWAY_FRAMES 0x14
#define SOUND_STOP 0xFF
#define SOUND_BEATEN 0xB2
#define DEFEAT_PACE_KEPT 0x87
#define DEFEAT_WAIT 0x40
#define DEFEAT_FALL 0x0100
#define KIND_PIECE 0x9E
#define PIECE_FIRST_SLOT 0x30
#define PIECE_END_SLOT 0x40
#define SOUND_PIECE 0x18
#define PIECE_COUNT_MASK 0x3F
#define OPEN_SCROLL_FLAG 0x80           /* g.stage_flags: the scroll opened on */
#define OPEN_SCROLL_FROM 1
#define OPEN_SCROLL_TO 5
#define SCROLL_OPENED_FROM_Y 0x0100u    /* it opens the scroll while its Y is $100 to $1BF */
#define SCROLL_OPENED_UNTIL_Y 0x01C0u

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* The scroll's X range, as the screens it starts and ends on. */
static void hold_scroll_x(uint8_t from, uint8_t to)
{
    g.scroll_x_min_screen = from;
    g.scroll_x_max = scroll_limit_with_screen(g.scroll_x_max, to);
}

/* The fraction of an 8.8 speed. */
static uint8_t speed_fraction(uint16_t speed)
{
    return step_fraction((int16_t)speed);
}

static uint8_t angle_to_player(const Object *o)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    return angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
}

/*
 * @routine 0BFB:570 RiseAtScreen3_0BFB
 * WHAT IT DOES: When the scroll reaches screen 3, holds the scroll there, starts rising and goes on a state.
 */
static void rise_at_screen_3(Object *o)
{
    if (g.x_hi_screen[0] != OPEN_SCREEN)
        return;
    hold_scroll_x(OPEN_SCREEN, OPEN_SCREEN);
    o->vy = RISE_SPEED;
    o->state++;
}

/*
 * @routine 0BFB:58D RiseToListEnd0BFB
 * WHAT IT DOES: Rises playing its list; when the list ends, rises faster with sprite set 4, frame 0, at Y low $4C, and goes on.
 */
static void rise_to_list_end(unsigned slot, Object *o)
{
    object_apply_velocity_y(slot);
    if (object_play_list(slot, stage7_list(STAGE7_LIST_RISE)) != FRAME_LIST_ENDED)
        return;
    o->vy = RISEN_SPEED;
    o->sprite_set = RISEN_SPRITES;
    o->frame = 0;
    object_set_px_y_in_screen(o, RISEN_Y_LOW);
    restart_animation(o);
    o->state++;
}

/*
 * @routine 0BFB:601 StartObjectsFromList0BFB
 * WHAT IT DOES: Starts its guards at its place: each record of its list names the slot, emptied, the kind and the start argument.
 */
static void start_guards(unsigned slot)
{
    Stage7Start start;

    for (unsigned index = 0; stage7_guard_start(index, &start); index++) {
        object_clear(start.slot);
        object_start_at_place(start.kind, slot, start.slot);
        g.objects[start.slot].start_arg = start.start_arg;
    }
}

/*
 * @routine 0BFB:5C9 OpenAndStartList0BFB
 * WHAT IT DOES: Rises playing its opening list; when it ends, sounds, starts its guards, can be hit, and goes on.
 */
static void open_and_start_guards(unsigned slot, Object *o)
{
    object_apply_velocity_y(slot);
    if (object_play_list(slot, stage7_list(STAGE7_LIST_OPEN)) != FRAME_LIST_ENDED)
        return;
    sound_play(SOUND_OPEN);
    start_guards(slot);
    o->hitbox_on = OPEN_HITBOX;
    o->pace |= OPEN_PACE;
    restart_animation(o);
    o->state++;
}

/*
 * @routine 0BFB:646 SteerTowardPlayer0BFB
 * WHAT IT DOES: Plays its list, turns its angle a step toward the point $20 above the player, speeds up by 2 while its speed's low
 * byte is below $80, and moves at that angle and speed.
 */
static void steer_toward_player(unsigned slot, Object *o)
{
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t target;

    (void)object_play_list(slot, stage7_list(STAGE7_LIST_STEER));
    target = angle_between_offset(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player), 0x0000,
                                  STEER_ABOVE);
    opener(o)->angle = turn_angle_toward(opener(o)->angle, target, STEER_TURN);
    if (speed_fraction(opener(o)->speed) < STEER_FASTEST_LOW)    /* reference SteerTowardPlayer0BFB (stage07_calls_c.c:773) tests the speed's fraction alone */
        opener(o)->speed = (uint16_t)(opener(o)->speed + STEER_SPEED_UP);
    object_set_velocity_from_angle(o, opener(o)->angle, opener(o)->speed);
    object_apply_velocity(slot);
}

/*
 * @routine 0BFB:6B7 BackAwayFromPlayer0BFB
 * WHAT IT DOES: First aims straight away from the player at speed $0080 for $14 frames; then moves so, and when the frames run out
 * steers again from a standstill.
 */
static void back_away_from_player(unsigned slot, Object *o)
{
    if (o->substate == 0) {
        opener(o)->angle = (uint8_t)(angle_to_player(o) + 0x80);
        opener(o)->speed = BACK_AWAY_SPEED;
        opener(o)->count = BACK_AWAY_FRAMES;
        o->substate++;
        return;
    }
    object_set_velocity_from_angle(o, opener(o)->angle, opener(o)->speed);
    object_apply_velocity(slot);
    if (--opener(o)->count == 0) {
        o->state = STATE_STEER;
        opener(o)->speed = 0;
    }
}

/*
 * @routine 0BFB:76A PieceOnCount0BFB
 * WHAT IT DOES: When its defeat count's low six bits are one of eight counts, starts a piece (kind $9E) in a free slot from $30 at
 * its place, with a sound and the speed of that count, moved once.
 */
static void piece_on_count(unsigned slot, Object *o)
{
    unsigned index;
    int piece;

    for (index = 0; index < STAGE7_PIECE_COUNTS; index++)
        if ((opener(o)->count & PIECE_COUNT_MASK) == stage7_piece_count(index))
            break;
    if (index == STAGE7_PIECE_COUNTS)
        return;
    piece = object_find_free(PIECE_FIRST_SLOT, PIECE_END_SLOT);
    if (piece < 0)
        return;
    object_start_at_place(KIND_PIECE, slot, (unsigned)piece);
    sound_play(SOUND_PIECE);
    /* object_find_free emptied the slot and object_start_at_place copies only the place: both speeds were 0. */
    g.objects[piece].vx = stage7_piece_speed_x(index);
    g.objects[piece].vy = stage7_piece_speed_y(index);
    object_apply_velocity((unsigned)piece);
}

/*
 * @routine 0BFB:6FC DefeatBySubstate0BFB
 * @routine 0BFB:714 DefeatSoundsAndRecord0BFB
 * @routine 0BFB:732 CountThenFall0BFB
 * @routine 0BFB:743 MoveThenOpenScroll0BFB
 * WHAT IT DOES: Beaten: first the sounds, its event recorded, its pace's bits 3 to 6 cleared and a wait of $40; when the wait runs
 * out it falls a pixel a frame, dropping pieces on its counts; while its Y is $100 to $1BF the scroll opens on from screen 1 to 5
 * and it goes.
 */
static void defeat(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0:
        sound_play(SOUND_STOP);
        sound_play(SOUND_BEATEN);
        (void)record_object_event(slot);
        o->pace &= DEFEAT_PACE_KEPT;
        opener(o)->count = DEFEAT_WAIT;
        o->substate++;
        break;
    case 1:
        if (--opener(o)->count == 0) {
            o->vy = DEFEAT_FALL;
            o->substate++;
        }
        break;
    case 2:
        object_apply_velocity_y(slot);
        opener(o)->count--;
        piece_on_count(slot, o);
        if (object_px_y(o) < SCROLL_OPENED_FROM_Y || object_px_y(o) >= SCROLL_OPENED_UNTIL_Y)
            break;
        g.stage_flags |= OPEN_SCROLL_FLAG;
        hold_scroll_x(OPEN_SCROLL_FROM, OPEN_SCROLL_TO);
        object_clear(slot);
        break;
    default:
        fault("opener defeat", "substate", o->substate, 3);   /* the table at $B70E has 3 entries (substates 0 to 2) */
        break;
    }
}

/*
 * @routine 0BFB:51F OpenWhenGuardsDown0BFB
 * WHAT IT DOES: While steering or backing away, once no guard in slots $49 to $4B stands (kind $2D in a state other than 2), it
 * cannot be hit, the three objects after it go on a state, and it is beaten.
 */
static void open_when_guards_down(unsigned slot, Object *o)
{
    if (o->state != STATE_STEER && o->state != STATE_BACK_AWAY)
        return;
    for (unsigned guard = GUARD_FIRST_CHECKED; guard < GUARD_END_CHECKED; guard++)
        if (g.objects[guard].kind == KIND_GUARD && g.objects[guard].state != GUARD_DOWN_STATE)
            return;
    o->hitbox_on = 0;
    for (unsigned after = 1; after <= 3; after++) {
        if (slot + after >= OBJECT_SLOTS) {
            fault("open_when_guards_down", "slot", slot + after, OBJECT_SLOTS);
            continue;
        }
        g.objects[slot + after].state++;
    }
    o->state = STATE_DEFEAT;
    o->substate = 0;
}

/*
 * @routine 0BFB:4B0 HoldGuardsAroundIt0BFB
 * @routine 0BFB:4FF RiseSteerByState0BFB
 * @routine 0BFB:555 State5WhenHitInState4_0BFB
 * @routine 0BFB:56C JustLoadRecord0BFB
 * WHAT IT DOES: Kind $2C. Opens fully once its guards are down; backs away when hit twice while steering; runs its state (0 its
 * record, 1 waits for screen 3, 2 rises, 3 opens, 4 steers at the player, 5 backs away, 6 beaten); while steering or backing away,
 * holds each standing guard of the three slots before it at its own place moved by that guard's offset.
 */
void stage7_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];

    open_when_guards_down(slot, o);
    if (o->hit_taken >= HITS_TO_BACK_AWAY && o->state == STATE_STEER) {
        o->state = STATE_BACK_AWAY;
        o->substate = 0;
    }
    switch (o->state) {
    case 0: (void)object_load_record(slot); break;
    case 1: rise_at_screen_3(o); break;
    case 2: rise_to_list_end(slot, o); break;
    case 3: open_and_start_guards(slot, o); break;
    case STATE_STEER: steer_toward_player(slot, o); break;
    case STATE_BACK_AWAY: back_away_from_player(slot, o); break;
    case STATE_DEFEAT: defeat(slot, o); break;
    default: fault("stage7_kind_2c", "state", o->state, 7); break;   /* the table at $B511 has 7 entries (states 0 to 6) */
    }
    if (o->state != STATE_STEER && o->state != STATE_BACK_AWAY)
        return;
    for (unsigned index = 0; index < GUARD_SLOTS; index++) {
        unsigned guard = slot - GUARD_SLOTS + index;
        Object *held;

        if (guard >= OBJECT_SLOTS) {
            fault("stage7_kind_2c", "slot", guard, OBJECT_SLOTS);
            continue;
        }
        held = &g.objects[guard];
        if (held->kind != KIND_GUARD || held->state >= GUARD_DOWN_STATE)
            continue;
        object_copy_place(slot, guard);
        /* A held guard's fractions are 0: nothing writes its vx, and its vy is set to 0 whenever it stops falling. */
        held->vx = stage7_guard_offset_x(index);
        held->vy = stage7_guard_offset_y(index);
        object_apply_velocity(guard);
    }
}
