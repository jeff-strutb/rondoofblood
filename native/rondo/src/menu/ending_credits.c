/*
 * ending_credits.c: the ending's objects that rise, fall, fly, bounce and scatter, and the credits' scroll (the record's
 * menu/ending.c, sector $010D, $010E). The objects that move the screen are in ending_objects.c.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/ending_tables.h"
#include "math/math.h"
#include "menu/ending.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/fault.h"
#include "system/state.h"

enum {
    SPRITE_SET = 3,
    CHANNEL_KIND_2 = LIST_KIND_ONCE,
    CREDIT_CHANNEL = 7,                 /* the list channel the credits' lists start on */
    CREDIT_LIST = 0x18,                 /* the first of four lists, by the frame count's two low bits */
    CREDIT_SCRIPT = 0x1A,
    CREDIT_HOLD = 6,
    CREDIT_LAST_STATE = 0x0A,
    SCRIPT_KIND_1 = 1,
    BAND_A = 1,                         /* the scroll slots of the bands: 1 and 2 are the screen's two halves' Y */
    BAND_B = 2,
    BAND_C = 5,
    BAND_D = 6,
    BANDS_EFFECT = 0x13,
    PIECE_FIRST = 0x10,                 /* the scattered pieces are the objects $10 to $2E */
    PIECE_LAST = 0x2E,
    PIECE_KIND = 0x1A,                  /* what they do: aim at a place */
    PIECE_FRAME_BASE = 0x40,
    FALL_FRAME_BASE = 0x72,
    AIM_X = 0x70,                       /* the place the scattered pieces aim at */
    AIM_Y = 0x58,
    AIM_SHIFT = 3,
    AIM_GRAVITY = 0x18,
    SINE_VALUE = 0x07FF,
    FALL_STEP = 0x60
};

/* The original's rising objects of kinds $0A and $20 add a delay to the byte at $345F plus their own number, which is the
   animation timer of the object before them (the column of animation timers starts at $3460). For object 0 that address is the
   byte before the column, the last slot's animation step, which is no timer: the only objects of these kinds are 3 (kind $0A)
   and 5 (kind $20) (the ending's place commands, gen/ending_data.c), so object 0 is a fault and gets its own timer. */
static uint8_t *timer_before(unsigned object)
{
    if (object == 0) {
        fault("EndingRiseFrame32", "object (the animation timer before object 0)", object, 0);
        return &g.objects[0].anim_timer;
    }
    return &g.objects[object - 1].anim_timer;
}

/* The end of three handlers that rise: after a move the state goes on when the Y low byte is at the mark. */
static void rise_to(Object *o, uint8_t mark)
{
    if (object_px_y_in_screen(o) == mark)
        o->state++;
}

/*
 * @routine 010D:4DE EndingRiseToY40
 * WHAT IT DOES: Shows sprite set 3 and waits a frame; then shows frame $0D and moves the object up a line each frame until its
 * Y low byte is $40, then sets flash flags $8D and goes on a state.
 */
void ending_rise_to_y40(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        o->sprite_set = SPRITE_SET;
        o->state++;
        break;
    case 1:
        break;
    case 2:
        o->frame = 0x0D;
        object_add_px_y_in_screen(o, -1);       /* DEC y_lo */
        if (object_px_y_in_screen(o) == 0x40) {
            o->sprite_attr = 0x8D;
            o->state++;
        }
        break;
    default:
        break;        /* the original's chain of compares returns for every state past 2 (EndingRiseToY40) */
    }
}

/*
 * @routine 010D:720 EndingRiseFrame31
 * WHAT IT DOES: Three stages: shows sprite set 3 and frame $31, slows its upward speed by 2 and holds $B0 frames; then waits the
 * hold out; then moves until its Y low byte is $48 and goes on a state.
 */
void ending_rise_frame_31(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        o->sprite_set = SPRITE_SET;
        o->frame = 0x31;
        object_set_vy_whole(o, (int8_t)(step_whole(o->vy) - 2));        /* DEC vy_hi twice */
        SCENE_TIMER(o) = 0xB0;
        o->state++;
        break;
    case 1:
        if (ending_hold_running(object))
            return;
        o->state++;
        break;
    case 2:
        object_apply_velocity(object);
        rise_to(o, 0x48);
        break;
    default:
        break;        /* the chain of compares returns for every state past 2 (EndingRiseFrame31) */
    }
}

/* The two that start a fall: stage 0 sets the speeds and the hold and delays the animation of the object before it, stage 1
   waits the hold out and shows frame $32, stage 2 moves until the Y low byte is $60. */
static void rise_frame_32(unsigned object, uint8_t hold, uint8_t delay)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        o->sprite_set = SPRITE_SET;
        o->vy = step_with_fraction(o->vy, 0x60);                        /* WR8 of vy_lo */
        object_set_vy_whole(o, (int8_t)(step_whole(o->vy) - 2));        /* DEC vy_hi twice */
        SCENE_TIMER(o) = hold;
        *timer_before(object) = (uint8_t)(*timer_before(object) + delay);       /* a byte add: the sum is stored in the byte */
        o->state++;
        break;
    case 1:
        if (ending_hold_running(object))
            return;
        o->frame = 0x32;
        o->state++;
        break;
    case 2:
        object_apply_velocity(object);
        rise_to(o, 0x60);
        break;
    default:
        break;        /* the chain of compares returns for every state past 2 (rise_frame32) */
    }
}

/*
 * @routine 010D:759 EndingRiseFrame32A
 * WHAT IT DOES: Three stages: shows sprite set 3, sets its downward speed $60 and slows its upward speed by 2, holds $90 frames
 * and adds $10 to the animation timer of the object before it; then waits the hold out and shows frame $32; then moves until
 * its Y low byte is $60 and goes on a state.
 */
void ending_rise_frame_32a(unsigned object)
{
    rise_frame_32(object, 0x90, 0x10);
}

/*
 * @routine 010D:7D6 EndingRiseFrame32B
 * WHAT IT DOES: As EndingRiseFrame32A, holding $A0 frames and adding $20.
 */
void ending_rise_frame_32b(unsigned object)
{
    rise_frame_32(object, 0xA0, 0x20);
}

/*
 * @routine 010D:7A0 EndingRiseWithList
 * WHAT IT DOES: Three stages: shows sprite set 3, slows its upward speed by 1 and holds $80 frames; then waits the hold out;
 * then plays the ending's list 7 and moves until its Y low byte is $68 and goes on a state.
 */
void ending_rise_with_list(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        o->sprite_set = SPRITE_SET;
        object_set_vy_whole(o, (int8_t)(step_whole(o->vy) - 1));        /* DEC vy_hi */
        SCENE_TIMER(o) = 0x80;
        o->state++;
        break;
    case 1:
        if (ending_hold_running(object))
            return;
        o->state++;
        break;
    case 2:
        (void)ending_play_list(object, 7);
        object_apply_velocity(object);
        rise_to(o, 0x68);
        break;
    default:
        break;        /* the chain of compares returns for every state past 2 (EndingRiseWithList) */
    }
}

/*
 * @routine 010E:19C EndingWaitForList
 * WHAT IT DOES: In its first state plays the ending's list its start argument names; when the list has ended and the argument
 * is not held (LIST_HOLDS) it goes on a state.
 */
void ending_wait_for_list(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state != 0)
        return;
    if (ending_play_list(object, o->start_arg) != FRAME_LIST_ENDED)
        return;
    if (!LIST_HOLDS(o))
        o->state++;
}

/*
 * @routine 010E:1B2 EndingFlyOff
 * WHAT IT DOES: Two stages: the first takes its speeds from the four tables of the overlay by its start argument; the second
 * moves the object until its hold has run out, then goes on a state.
 */
void ending_fly_off(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        o->vx = ending_fly_speed(0, o->start_arg);
        o->vy = ending_fly_speed(1, o->start_arg);
        o->state++;
        break;
    case 1:
        object_apply_velocity(object);
        if (--SCENE_TIMER(o) == 0)
            o->state++;
        break;
    default:
        break;        /* the chain of compares returns for every state past 1 (EndingFlyOff) */
    }
}

/*
 * @routine 010E:102 EndingDropAndBounce
 * WHAT IT DOES: Three stages: the first starts the raster effect $13 (its first line 0), sets the scroll's Y slots (1 and 5 to
 * $2F, 2 and 6 to $AF), sprite set 3, frame 1 and X speed $C0; the second adds $60 to the downward speed each frame and moves
 * the object until its Y is $60 or more, then fixes it at $60 (Y and X); the third adds $10 to the hold byte each frame and
 * bounces the object by the sine of it ($07FF scaled, the product's top byte) while the byte is not negative, shifting scroll
 * slots 1 and 2 against it; when it goes negative it fixes the object at Y $60, the slots at $2F and $AF, and goes on a state.
 */
void ending_drop_and_bounce(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        ending_set_bands(0x002F, 0x002F, 0x00AF, 0x00AF);       /* WR8 of the bands' y_lo, and the raster effect */
        g.raster_arg = 0;
        o->sprite_set = SPRITE_SET;
        o->frame = 1;
        o->vx = step_with_fraction(o->vx, 0xC0);        /* WR8 of vx_lo */
        o->state++;
        break;
    case 1: {
        o->vy = (int16_t)(o->vy + FALL_STEP);
        object_apply_velocity(object);
        if (object_px_y_in_screen(o) >= 0x60) {
            object_set_px_y_in_screen(o, 0x60);         /* WR8 of y_lo and x_lo */
            object_set_px_x_in_screen(o, 0x60);
            o->state++;
        }
        break;
    }
    case 2: {
        /* The object's hold byte is the bounce's angle here: $10 added a frame in the byte; bit 7 set ends it. */
        uint8_t angle = (uint8_t)(SCENE_TIMER(o) + 0x10);

        SCENE_TIMER(o) = angle;
        if (angle >= 0x80) {
            object_set_px_y_in_screen(o, 0x60);
            o->state++;
            g.scroll_y[BAND_A] = scroll_with_px_in_screen(g.scroll_y[BAND_A], 0x2F);
            g.scroll_y[BAND_B] = scroll_with_px_in_screen(g.scroll_y[BAND_B], 0xAF);
        } else {
            uint8_t bounce = (uint8_t)step_whole(scale_by_sine(angle, SINE_VALUE));

            /* the original adds to and subtracts from the product's top byte and stores each result in its byte (y_lo of the
               object, y_lo of scroll 1 and 2): the casts are those stores */
            object_set_px_y_in_screen(o, (uint8_t)(0x60 + bounce));
            g.scroll_y[BAND_A] = scroll_with_px_in_screen(g.scroll_y[BAND_A], (uint8_t)(0x2F - bounce));
            g.scroll_y[BAND_B] = scroll_with_px_in_screen(g.scroll_y[BAND_B], (uint8_t)(0xAF - bounce));
        }
        break;
    }
    default:
        break;        /* the chain of compares returns for every state past 2 (EndingDropAndBounce) */
    }
}

/*
 * @routine 010D:36A EndingAimAtPlace
 * WHAT IT DOES: Two stages: the first makes the object's speed the distance to the place (X $70, Y $58) times 8 (16-bit) and
 * goes on a state; the second adds $18 to the downward speed and moves.
 */
void ending_aim_at_place(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        uint16_t dx = (uint16_t)(object_px_x(o) - AIM_X);
        uint16_t dy = (uint16_t)(object_px_y(o) - AIM_Y);

        dx = (uint16_t)(dx << AIM_SHIFT);
        dy = (uint16_t)(dy << AIM_SHIFT);
        o->vx = (int16_t)dx;
        o->vy = (int16_t)dy;
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    o->vy = (int16_t)(o->vy + AIM_GRAVITY);
    object_apply_velocity(object);
}

/*
 * @routine 010D:239 EndingCreditScrollStart
 * WHAT IT DOES: Every frame starts list $18 plus the frame count's two low bits on channel 7 as kind 2. In its first state it
 * also starts script $1A on slot 0, holds the object 6 frames, moves the first scroll's X high byte and Y high byte and Y low
 * byte, and goes on a state. In the next states, until state $0A, once the hold has run out it takes the first scroll's X and Y
 * high bytes from a table by state, holds 6 frames and goes on a state.
 */
void ending_credit_scroll_start(unsigned object)
{
    Object *o = &g.objects[object];

    list_channel_start(CREDIT_CHANNEL, CHANNEL_KIND_2, (uint8_t)(CREDIT_LIST + (g.frame_tick & 3)));
    if (o->state == 0) {
        script_slot_start(0, SCRIPT_KIND_1, CREDIT_SCRIPT);
        SCENE_TIMER(o) = CREDIT_HOLD;
        g.scroll_x[0] = scroll_add_screen(g.scroll_x[0], 1);                    /* INC x_hi[0] */
        g.scroll_y[0] = scroll_add_screen(g.scroll_y[0], 1);                    /* INC y_hi[0] */
        g.scroll_y[0] = scroll_add_px_in_screen(g.scroll_y[0], -1);             /* DEC y_lo[0]: a byte step, no borrow */
        o->state++;
        return;
    }
    if (o->state == CREDIT_LAST_STATE)
        return;
    if (ending_hold_running(object))
        return;
    /* the tables give the X and Y screens (x_hi[0] and y_hi[0] are all this writes) */
    g.scroll_x[0] = scroll_with_screen(g.scroll_x[0], ending_credit_scroll_x(o->state));
    g.scroll_y[0] = scroll_with_screen(g.scroll_y[0], ending_credit_scroll_y(o->state));
    SCENE_TIMER(o) = CREDIT_HOLD;
    o->state++;
}

/*
 * @routine 010D:298 EndingFallingPiece
 * WHAT IT DOES: Two stages: the first takes its Y speed from a table by its number, shows sprite set 3 and frame $72 plus its
 * number and goes on a state; after that each frame it sets flash flags from a table by bit 2 of its number plus the frame
 * count, moves, and sets its Y high byte to 1 once it is negative with a non-negative Y low byte.
 */
void ending_falling_piece(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->vy = step_with_whole(o->vy, step_whole(ending_piece_speed(object)));     /* WR8 of vy_hi: the table holds the speed's whole part */
        o->sprite_set = SPRITE_SET;
        o->frame = (uint8_t)(object + FALL_FRAME_BASE);
        o->state++;
        return;
    }
    /* bit 2 of the byte sum object + tick is bit 2 of the sum itself: the sum's wrap does not reach it */
    o->sprite_attr = ending_piece_attribute(((unsigned)object + g.frame_tick) >> 2 & 1u);
    object_apply_velocity(object);
    if (object_above_screen(o) && object_px_y_in_screen(o) < 0x80)
        object_set_px_y(o, (uint16_t)(0x100 + object_px_y_in_screen(o)));      /* WR8 of y_hi: 1, the low byte as it is */
}

/*
 * @routine 010D:2E8 EndingPieceSpawn
 * WHAT IT DOES: Two stages: the first waits for object 1's X to be $0078 (high byte 0, low $78) and goes on a state; the second
 * makes objects $10 to $2E: each emptied, sprite set 3, kind $1A (aim at a place), frame $40 plus its number, X low and Y low
 * from two tables; then clears object 1's frame and empties itself.
 */
void ending_piece_spawn(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        if (object_px_x(&g.objects[1]) == 0x78)
            o->state++;
        return;
    }
    for (unsigned piece = PIECE_FIRST; piece <= PIECE_LAST; piece++) {
        object_clear(piece);
        g.objects[piece].sprite_set = SPRITE_SET;
        g.objects[piece].kind = PIECE_KIND;
        g.objects[piece].frame = (uint8_t)(piece + PIECE_FRAME_BASE);
        object_set_px_x_in_screen(&g.objects[piece], ending_scatter_x(piece));      /* WR8 of x_lo and y_lo */
        object_set_px_y_in_screen(&g.objects[piece], ending_scatter_y(piece));
    }
    g.objects[1].frame = 0;
    object_clear(object);
}
