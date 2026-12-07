/*
 * stage1_kinds.c: stage 1's objects of the overlay at sector 025B (the record's src/rondo/object/enemies_l8_st12.c, the
 * routines the stage's object stream names for its kinds $21 to $26). The slot $10 they watch is one of the stage's own
 * objects (its state says how far the stage's opening has gone and its SEQUENCE_FALL is a fall they follow); the record does not
 * name it, and neither do these.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage1_boss.h"
#include "system/channels.h"

#define WATCHED_SLOT 0x10u              /* the stage object these kinds follow (the record's slot $10) */
#define WATCHED_STATE_STARTED 4u        /* its state from which the lists change */

/* The own state of the stage's small kinds: one byte, and kind $25's and $2A's second. */
typedef OBJECT_OWN_VIEW {
    uint8_t first;                      /* kinds $22 and $25: 1 once the list has been switched (kind $25: the slow list is running);
                                           kind $26: 1 once it has waited its one round; kind $28: the boss's mode its frame was last
                                           picked for */
    uint8_t second;                     /* kind $25: frames left of its wait (state 2); kind $2A: frames left of its flight */
} Stage1Small;
OBJECT_OWN_FITS(Stage1Small);
#define LIST_SWITCHED(o) (OBJECT_OWN(Stage1Small, o)->first)
#define WAIT_COUNT(o) (OBJECT_OWN(Stage1Small, o)->second)
#define DRIFT_STARTED(o) (OBJECT_OWN(Stage1Small, o)->first)
#define SEEN_MODE(o) (OBJECT_OWN(Stage1Small, o)->first)
#define THROW_TIMER(o) (OBJECT_OWN(Stage1Small, o)->second)

/*
 * @routine 025B:148 LoadRecordPlaceByKind
 * WHAT IT DOES: In state 0 loads the record, sets sprite set 6 and the frame from a table by start_arg; when the object's
 * scroll-band byte is 0 it is placed at X $0120 with a Y low byte from a second table, and that byte takes the low nibble 6.
 * WAITS: no.
 */
void object_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t frame, y_in_screen;

    if (!object_load_if_new(slot))
        return;
    o->sprite_set = 6;
    kind21_place(o->start_arg, &frame, &y_in_screen);
    o->frame = frame;
    if (o->scroll_band != 0)
        return;
    /* only a kind $21 the sequence started gets here (the stream's have scroll band $86): its place is the sequence object's copied,
       and that object's place is the stream's (Y 1, fraction 0) and never moves (stage 0's scroll Y stays 0, so no Y scroll, and nothing
       moves it): the Y screen and both fractions are 0, so the pixels are the whole values */
    o->x = (uint32_t)0x0120 << 8;
    o->y = (uint32_t)y_in_screen << 8;
    o->scroll_band = (uint8_t)((o->scroll_band & 0xF0) | 0x06);
}

/*
 * @routine 025B:1BC LoadRecordThenStepListByKind
 * WHAT IT DOES: In state 0 loads the record and moves the object one screen left (X high less one); then steps an animation list
 * picked by start_arg (two entries each): the first of its two while its list is switched; when it is not, the second
 * pair while the watched object's state is under 4, else from the start with the list switched.
 * WAITS: no.
 */
void object_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned entry = o->start_arg;

    if (object_load_if_new(slot))
        o->x = (o->x - 0x10000u) & OBJ_POS_MASK;      /* one screen ($100 pixels) to the left: the screen byte less one, wrapping in its byte */
    if (LIST_SWITCHED(o) == 0) {
        if (g.objects[WATCHED_SLOT].state >= WATCHED_STATE_STARTED) {
            o->anim_step = 0;
            o->anim_timer = 0;
            LIST_SWITCHED(o)++;
        } else {
            entry += 2;
        }
    }
    (void)object_play_list(slot, kind22_list(entry));
}

/*
 * @routine 025B:229 LoadRecordSinkThenStepListByKind
 * WHAT IT DOES: In state 0 loads the record and moves the object one screen left; then adds the watched object's fall to its Y
 * low byte and steps the animation list picked by start_arg.
 * WAITS: no.
 */
void object_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_load_if_new(slot))
        o->x = (o->x - 0x10000u) & OBJ_POS_MASK;      /* one screen ($100 pixels) to the left: the screen byte less one, wrapping in its byte */
    object_add_px_y_in_screen(o, SEQUENCE_FALL(&g.objects[WATCHED_SLOT]));
    (void)object_play_list(slot, kind23_list(o->start_arg));
}

/*
 * @routine 025B:1A1 LoadRecordThenSinkByF3520
 * WHAT IT DOES: In state 0 loads the record, sets the frame 6 and moves the object one screen left; then adds the watched object's
 * fall to its Y low byte.
 * WAITS: no.
 */
void object_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_load_if_new(slot)) {
        o->frame = 6;
        o->x = (o->x - 0x10000u) & OBJ_POS_MASK;      /* one screen ($100 pixels) to the left: the screen byte less one, wrapping in its byte */
    }
    object_add_px_y_in_screen(o, SEQUENCE_FALL(&g.objects[WATCHED_SLOT]));
}

/*
 * @routine 025B:266 StateMachineWithSoundAndList
 * WHAT IT DOES: An object of several phases. State 0 loads the record. State 1 waits on the watched object's state (3 or
 * 6): it steps the animation list (the fast one, or the slow one while its list is switched), plays sound $72 when the scroll's
 * second X low byte is clear and the watched state is 3, and at state 6 goes on. State 2 counts its wait down and goes on.
 * Later states fall, and once off screen to the left start list channel 5 with list $82 and clear the object.
 * WAITS: no.
 */
void object_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned watched;

    if (object_load_if_new(slot)) {
        o->x = (o->x - 0x10000u) & OBJ_POS_MASK;      /* one screen ($100 pixels) to the left: the screen byte less one, wrapping in its byte */
        return;
    }
    if (o->state == 1) {
        bool slow, sound = false;

        watched = g.objects[WATCHED_SLOT].state;
        if (watched == 6) {
            o->frame = 0x1C;
            o->state++;
            WAIT_COUNT(o) = 0x0A;
            return;
        }
        if (watched == 3 && LIST_SWITCHED(o) == 0 && (scroll_px_in_screen(g.scroll_x[1]) & 0x7F) == 0)
            sound = true;
        slow = LIST_SWITCHED(o) != 0 || sound;
        if (!slow) {
            (void)object_play_list(slot, kind25_list(false));
            return;
        }
        if (sound) {
            sound_play(0x72);
            o->anim_step = 0;
            o->anim_timer = 0;
            LIST_SWITCHED(o)++;
        }
        if (object_play_list(slot, kind25_list(true)) == FRAME_LIST_ENDED)
            LIST_SWITCHED(o) = 0;
        return;
    }
    if (o->state == 2) {
        WAIT_COUNT(o)--;
        if (WAIT_COUNT(o) == 0) {
            o->scroll_band = (uint8_t)((o->scroll_band & 0xF0) | 0x05);
            o->state++;
        }
        return;
    }
    object_set_px_y_in_screen(o, (uint8_t)(object_px_y_in_screen(o) + 1));
    if (object_px_x_in_screen(o) >= 0x80 || object_px_x_signed(o) >= 0)
        return;
    list_channel_start(5, LIST_KIND_ONCE, 0x82);
    object_clear(slot);
}

/*
 * @routine 025B:308 DriftRecordThenMoveWithJitter
 * WHAT IT DOES: In state 0 loads the record and sets the speed X -$18 (high byte $E8), Y $0C (high byte). When the watched
 * object's state is 4 or more and start_arg is 0 it waits one round, shows frame $1D, then moves by its speed, nudging X
 * and Y back by random amounts of up to 15 when they are off the edge.
 * WAITS: no.
 */
void object_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_load_if_new(slot)) {
        o->vx = (int16_t)0xE800;        /* whole: the slot was emptied (spawn row), its speeds' fractions are 0 */
        o->vy = 0x0C00;
        return;
    }
    if (g.objects[WATCHED_SLOT].state < WATCHED_STATE_STARTED || o->start_arg != 0)
        return;
    if (DRIFT_STARTED(o) == 0) {
        DRIFT_STARTED(o)++;
        o->frame = 0x1D;
        return;
    }
    object_apply_velocity(slot);
    if (object_px_x_in_screen(o) >= 0x80 && object_px_x_signed(o) < 0) {
        o->x = (o->x + 0x10000u) & OBJ_POS_MASK;    /* the pixel's high byte up one */
        object_set_px_x_in_screen(o, (uint8_t)(object_px_x_in_screen(o) + (next_random(&g.random) & 0x0F)));
    }
    if (object_px_y_in_screen(o) >= 0x80 || object_px_y(o) < 0x100)
        return;
    o->y = (o->y - 0x10000u) & OBJ_POS_MASK;       /* the pixel's high byte down one */
    object_set_px_y_in_screen(o, (uint8_t)(object_px_y_in_screen(o) - (next_random(&g.random) & 0x0F)));
}

/*
 * @routine 025A:6BA LoadRecordOrCapPlayerX
 * WHAT IT DOES: In state 0 loads the object's record; later it keeps the player's X low byte below $C0 (the player's slot 0
 * is set back to $BF when it reaches $C0).
 * WAITS: no.
 */
void object_kind_2c(unsigned slot)
{
    if (g.objects[slot].state == 0) {
        object_load_record(slot);
        return;
    }
    if (object_px_x_in_screen(&g.objects[0]) >= 0xC0)
        object_set_px_x_in_screen(&g.objects[0], 0xBF);
}

/*
 * @routine 025C:5F8 FollowObject19ThenStepListByMode
 * WHAT IT DOES: In state 0 loads the record. Later it takes the place of slot $19 (the boss), restarts its animation when slot $19's
 * mode changed, and shows a frame by that mode: from the overlay's table when the entry is below $80, otherwise by
 * stepping the list the entry names (its low nibble).
 * WAITS: no.
 */
void object_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t mode, entry;

    if (o->state == 0) {
        object_load_record(slot);
        return;
    }
    object_copy_place(0x19, slot);
    mode = BOSS_MODE(&g.objects[0x19]);
    if (mode != SEEN_MODE(o)) {
        o->anim_step = 0;
        o->anim_timer = 0;
    }
    SEEN_MODE(o) = mode;
    entry = kind28_entry(mode);
    if ((entry & 0x80) == 0) {
        o->frame = entry;
        return;
    }
    (void)object_play_list(slot, kind28_list(entry & 0x0F));
}

/*
 * @routine 025D:040 LoadRecordFlashByNumberThenMoveOrClear
 * WHAT IT DOES: In state 0 loads the record, gives it the speed X -$0400 and Y -$0180 and the flash attribute from the overlay's
 * table by its number. Later it steps its animation list and moves, or is emptied when the list ends.
 * WAITS: no.
 */
void object_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        o->vy = (int16_t)0xFE80;
        o->vx = (int16_t)0xFC00;        /* whole: started in a slot object_find_free emptied (stage1_boss.c, stage1_end.c), the fraction is 0 */
        o->sprite_attr = kind2f_attribute(PIECE_NUMBER(o));
        return;
    }
    if (object_play_list(slot, kind2f_list()) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity(slot);
}

/*
 * @routine 025D:0C0 LoadRecordRandomLiftThenMoveOrClear
 * WHAT IT DOES: In state 0 loads the record, gives it a random Y speed high byte from -$10 to $0F and the X speed high byte $18,
 * moves it once and then sets its speed from the angle $68 at radius $0100. Later it steps its animation list and moves, or is
 * emptied when the list ends.
 * WAITS: no.
 */
void object_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        AngleVelocity v;

        object_load_record(slot);
        o->vy = (int16_t)(((int)(next_random(&g.random) & 0x1F) - 0x10) * 0x100);   /* whole: started in an emptied slot (stage1_end.c trail), the fractions are 0 */
        o->vx = 0x1800;
        object_apply_velocity(slot);
        v = velocity_from_angle(0x68, 0x0100);
        o->vx = (int16_t)v.x;
        o->vy = (int16_t)v.y;
        return;
    }
    if (object_play_list(slot, kind30_list()) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity(slot);
}

/*
 * @routine 025A:6CF StartAtX120OrApplyVelocity
 * WHAT IT DOES: In state 0 loads the object's record and sets its frame $6F, X position $0120, Y position $0038 and X speed -$0020
 * (high byte $FF, low byte $E0); later it moves by its speed.
 * WAITS: no.
 */
void object_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        object_apply_velocity(slot);
        return;
    }
    object_load_record(slot);
    o->frame = 0x6F;
    object_set_px_x(o, 0x0120);
    object_set_px_y(o, 0x0038);
    o->vx = (int16_t)0xFFE0;
}

/*
 * @routine 025B:182 LoadRecordAtPlayerPlace
 * WHAT IT DOES: In state 0 loads the record and takes slot 0's X and Y low bytes; its scroll-band byte takes the low nibble 1.
 * WAITS: no.
 */
void object_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (!object_load_if_new(slot))
        return;
    /* kind $31 is made only by the sequence's state 8, which empties the slot first and gives it no place: screens and fractions 0 */
    o->x = (uint32_t)object_px_x_in_screen(&g.objects[0]) << 8;
    o->y = (uint32_t)object_px_y_in_screen(&g.objects[0]) << 8;
    o->scroll_band = (uint8_t)((o->scroll_band & 0xF0) | 0x01);
}

/*
 * @routine 025C:534 LoadRecordThrowByNumber
 * @routine 025C:58E FallThenTurnAtTimerEnd
 * @routine 025C:5B8 StepListCBThenMoveOrClear
 * @routine 025C:51C JumpByStateTable025C51C
 * WHAT IT DOES: A piece thrown from the boss, three states (the overlay's table at $BD2E). State 0 loads the record, then gives it the
 * speed (both axes) and the timer the overlay's tables hold for its number, and the frame $28 plus the number.
 * State 1 pulls it down and moves it; when its timer counts down to zero it takes sprite set 3, frame 0, the speed X -$0400, Y -$0100,
 * clears the animation and goes to the next state. State 2 steps an animation list while it moves by its speed, and empties it when
 * the list ends. The state is 0 at the start, load_record makes it 1, state 1 raises it to 2, and state 2 empties the object: only
 * these three are reached.
 * WAITS: no.
 */
void object_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: {
        Kind2aThrow t;

        object_load_record(slot);
        t = kind2a_throw(PIECE_NUMBER(o));
        o->vx = t.vx;
        o->vy = t.vy;
        THROW_TIMER(o) = t.timer;
        o->frame = (uint8_t)(PIECE_NUMBER(o) + 0x28);
        break;
    }
    case 1:
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        THROW_TIMER(o)--;
        if (THROW_TIMER(o) == 0) {
            o->sprite_set = 3;
            o->frame = 0;
            object_set_vx_whole(o, -4);     /* the fraction is live: the throw's X speed by the piece's number (0xC0, 0xC0, 0, 0xC0, 0, 0xC0, 0x30) stays */
            o->vy = (int16_t)0xFF00;
            o->anim_step = 0;
            o->anim_timer = 0;
            o->state++;
        }
        break;
    case 2:
        if (object_play_list(slot, kind2a_list()) == FRAME_LIST_ENDED)
            object_clear(slot);
        else
            object_apply_velocity(slot);
        break;
    default:
        fprintf(stderr, "rondo: object_kind_2a: state %u is outside 0 to 2\n", (unsigned)(o->state));
        exit(1);
    }
}

/*
 * @routine 0519:36D StepFallingItem
 * WHAT IT DOES: A small thing that falls and then goes away (what an enemy turns into when it dies: kinds $9B on). In state 0 it
 * loads its record, resets its animation and takes its Y speed from the overlay's table by its kind less $9B. Each frame after, it
 * moves down by its Y speed, clears its flash flag and steps the animation list the overlay's second table names for the kind;
 * when the list ends the object is emptied.
 * WAITS: no.
 */
void object_kind_debris(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t index = (uint8_t)(o->kind - 0x9B);

    if (o->state == 0) {
        uint16_t speed;

        object_load_record(slot);
        o->anim_step = 0;
        o->anim_timer = 0;
        speed = debris_speed(index);
        o->vy = (int16_t)speed;
        return;
    }
    object_apply_velocity_y(slot);
    o->sprite_attr = 0;
    if (object_play_list(slot, debris_list(index)) == FRAME_LIST_ENDED)
        object_clear(slot);
}
