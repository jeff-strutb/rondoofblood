/*
 * scene_objects.c: the scene objects of the title, the attract scene and the opening: every object slot with a kind is
 * stepped once a frame by the handler its kind names (the table of 20 kinds at the front end's overlay), as entry 3
 * of the overlay did. A handler keeps its place in the object's own state and runs one step of it a frame.
 *
 * Kinds 1 and 20 are the glyph objects of glyph_reveal.c.
 */
#include <stdint.h>

#include "data/menu_tables.h"
#include "math/math.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/state.h"
#include "video/video.h"

enum {
    KINDS = 20,
    KIND_DEBRIS = 8,
    KIND_DRIFT = 0x0B,
    SCENE_SPRITES = 3,                  /* the sprite set the scene's pictures use */
    DEBRIS_FIRST = 0x1E,                /* the debris fills the objects from here down to 4 */
    MIRROR_FROM_TILE = 0x117,           /* the block of tiles a mirror turns round, and where it goes */
    MIRROR_TO_TILE = 0x2CE,
    MIRROR_WORDS = 0x70 + 27 * 256,
    SCROLL_LAYER = 0
};

/*
 * @routine 00C2:1B0 PlayFrameListOnce
 * WHAT IT DOES: Kind 2: until it has a state, plays the animation list its start argument names; when the list ends
 * it moves on to its next state.
 */
static void play_frame_list_once(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state != 0)
        return;
    if (object_frame_list(object, o->start_arg) == FRAME_LIST_ENDED)
        o->state++;
}

/*
 * @routine 00C2:1C1 SlideForCount
 * WHAT IT DOES: Kind 3: on its first frame the object is given a speed of one dot a frame, up for a start argument of
 * 0 and left for 1; then it moves for as many frames as its count holds, and goes to its next state.
 */
static void slide_for_count(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        /* a kind 3 object is placed by command 14 (place_object: object_clear first), so its speeds are 0 here: the whole speed is the table's */
        o->vx = menu_slide_speed(0, o->start_arg);
        o->vy = menu_slide_speed(1, o->start_arg);
        o->state++;
    } else if (o->state == 1) {
        object_apply_velocity(object);
        if (--SCENE_TIMER(o) == 0)
            o->state++;
    }
}

/* The cue the Animate handlers end in: a script slot 1 start when the frame changes to a nonzero frame. */
static void cue_when_changed(unsigned object, FrameStep step, uint8_t script, bool slot_zero_must_be_free)
{
    Object *o = &g.objects[object];

    if (step != FRAME_CHANGED || o->frame == 0)
        return;
    if (slot_zero_must_be_free && g.script_slots[0].kind != 0)
        return;
    script_slot_start(1, 1, script);
}

/*
 * @routine 00C2:1EC AnimateAndCueSeven
 * @routine 00C2:20E AnimateList1AndCueSeven
 * WHAT IT DOES: Kinds 17 and 18: on its first frame gives the object sprite set 3 and state 1; then steps frame list 0
 * (kind 18: list 1), and when the frame changes to a nonzero one starts script 7 on script slot 1.
 */
static void animate_and_cue_seven(unsigned object, unsigned list)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->sprite_set = SCENE_SPRITES;
        o->state++;
    }
    cue_when_changed(object, object_frame_list(object, list), 7, false);
}

static void kind_17(unsigned object) { animate_and_cue_seven(object, 0); }
static void kind_18(unsigned object) { animate_and_cue_seven(object, 1); }

/*
 * Proof for every scroll write of the scene objects (the attract script, menu_tables / gen menu_data.c): each scene of the script
 * begins with command 0, whose screen_clear zeroes scroll entries 0 and 2 whole (fractions and screens included), and the
 * only writers of those entries in a scene are the kinds in this file (the script-slot scripts, channels.c, never touch
 * a scroll; attract.c and title.c wrote theirs before the reset). Every write below changes pixels and screens, never the
 * fraction, so the fraction stays 0. Which kinds a scene holds, from the script: $0550 kind 19; $0BB0 kinds 4 and 5; $0D50 kind 6;
 * $0F20 kind 9; $1160 kinds 10 and 11; $14A0 kind 12 (with 13 to 16). So within a scene one kind owns an entry, and the
 * byte the original left alone is the byte it held since the clear: 0 for the screens kind 5, 6 and 19 never write, as stated at each.
 */

/*
 * @routine 00C2:21F AnimateAndCueNine
 * @routine 00C2:252 AnimateList9AndCueNine
 * WHAT IT DOES: Kinds 13 and 14: on its first frame gives the object sprite set 3 and state 1; then, while the scroll
 * is still (the layer's X high, Y high and Y low bytes all zero), steps frame list 8 (kind 14: list 9) and, when the
 * frame changes to a nonzero one and script slot 0 is idle, starts script 9 on script slot 1.
 */
static void animate_and_cue_nine(unsigned object, unsigned list)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->sprite_set = SCENE_SPRITES;
        o->state++;
    }
    if ((scroll_screen(g.scroll_x[SCROLL_LAYER]) | scroll_screen(g.scroll_y[SCROLL_LAYER]) | scroll_px_in_screen(g.scroll_y[SCROLL_LAYER])) != 0)
        return;
    cue_when_changed(object, object_frame_list(object, list), 9, true);
}

static void kind_13(unsigned object) { animate_and_cue_nine(object, 8); }
static void kind_14(unsigned object) { animate_and_cue_nine(object, 9); }

/*
 * @routine 00C2:26E BlinkScrollFlag
 * WHAT IT DOES: Kind 19: counts frames in its count and sets the scroll's X high byte to 1 once the count's low seven
 * bits reach $78, else to 0.
 */
static void kind_19(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0)
        o->state++;
    SCENE_TIMER(o)++;
    /* Scene $0550 holds kind 19 alone with a scroll writer: X's low byte stays 0 from the clear, so the pixel is the high byte's whole screen. */
    g.scroll_x[SCROLL_LAYER] = scroll_with_px(g.scroll_x[SCROLL_LAYER], (SCENE_TIMER(o) & 0x7F) >= 0x78 ? 0x0100 : 0);
}

/*
 * @routine 00C2:286 MirrorVramBlock
 * WHAT IT DOES: Kind 4: on its second frame mirrors a block of tiles left to right: each word of 7,024 words
 * from tile $117 has the bits of its low byte reversed and is written from tile $2CE on; then the object is cleared.
 */
static void kind_4(unsigned object)
{
    static uint16_t mirrored[MIRROR_WORDS];
    Object *o = &g.objects[object];
    unsigned i, bit;

    if (o->state == 0) {
        o->state++;
        return;
    }
    for (i = 0; i < MIRROR_WORDS; i++) {
        uint16_t word = tile_word(MIRROR_FROM_TILE, i);
        uint8_t reversed = 0;

        for (bit = 0; bit < 8; bit++)
            reversed |= (uint8_t)(((word >> bit) & 1) << (7 - bit));
        mirrored[i] = (uint16_t)((word & 0xFF00) | reversed);
    }
    tile_words_put(MIRROR_TO_TILE, 0, mirrored, MIRROR_WORDS);
    object_clear(object);
}

/*
 * @routine 00C2:2F0 NudgeScrollIn
 * WHAT IT DOES: Kind 5, three states: the first frame only advances; state 1 adds one to the scroll's X low byte and,
 * when it wraps, one to the Y high byte and goes on; state 2 adds one a frame until it reaches $80 and goes on.
 */
static void kind_5(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->state++;
    } else if (o->state == 1) {
        /* Scene $0BB0: nothing writes X's screen byte (kind 19 is not in the scene), so it is 0 and the pixel wraps at 8 bits alone. */
        g.scroll_x[SCROLL_LAYER] = scroll_with_px(g.scroll_x[SCROLL_LAYER], (uint8_t)(scroll_px(g.scroll_x[SCROLL_LAYER]) + 1));
        if (scroll_px(g.scroll_x[SCROLL_LAYER]) != 0)
            return;
        g.scroll_y[SCROLL_LAYER] = (g.scroll_y[SCROLL_LAYER] + 0x10000u) & OBJ_POS_MASK;
        o->state++;
    } else if (o->state == 2) {
        g.scroll_x[SCROLL_LAYER] = scroll_with_px(g.scroll_x[SCROLL_LAYER], (uint8_t)(scroll_px(g.scroll_x[SCROLL_LAYER]) + 1));
        if (scroll_px(g.scroll_x[SCROLL_LAYER]) == 0x80)
            o->state++;
    }
}

/*
 * @routine 00C2:319 DropAndShakeScreen
 * WHAT IT DOES: Kind 6, three states: the first frame gives the object a downward speed and the scroll's Y low byte
 * $FF; state 1 speeds the object up and moves it and the scroll down until the scroll runs out, then cues script 10
 * on script slot 1 and waits $10 frames; state 2 shakes the scroll sideways by a random amount each frame until the
 * wait ends, then stops.
 */
static void kind_6(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->state++;
        o->vy = 0x0200;         /* state 0 is the first frame after the place command emptied the object: its speed was 0 */
        /* scene $0D50: Y is 0 whole from the clear (kind 6 never writes its screen byte), so the pixel is 0xFF */
        g.scroll_y[SCROLL_LAYER] = scroll_with_px(g.scroll_y[SCROLL_LAYER], 0xFF);
    } else if (o->state == 1) {
        unsigned borrow, take;

        o->vy = (int16_t)(o->vy + 0x40);
        borrow = scroll_fraction(o->y) < step_fraction(o->vy);
        o->y = scroll_with_fraction(o->y, (uint8_t)(scroll_fraction(o->y) - step_fraction(o->vy)));
        take = (unsigned)step_whole(o->vy) + borrow;
        if (scroll_px(g.scroll_y[SCROLL_LAYER]) >= take) {
            g.scroll_y[SCROLL_LAYER] = scroll_with_px(g.scroll_y[SCROLL_LAYER], (uint16_t)(scroll_px(g.scroll_y[SCROLL_LAYER]) - take));
            return;
        }
        g.scroll_y[SCROLL_LAYER] = scroll_with_px(g.scroll_y[SCROLL_LAYER], 0);
        script_slot_start(1, 1, 0x0A);
        SCENE_TIMER(o) = 0x10;
        o->state++;
    } else if (o->state == 2) {
        g.scroll_x[SCROLL_LAYER] = scroll_with_px(g.scroll_x[SCROLL_LAYER], (uint16_t)((next_random(&g.random) & 0x07) << 1));
        if (--SCENE_TIMER(o) != 0)
            return;
        g.scroll_x[SCROLL_LAYER] = scroll_with_px(g.scroll_x[SCROLL_LAYER], 0);
        o->state++;
    }
}

/*
 * @routine 00C2:3B3 ScatterDebris
 * WHAT IT DOES: Fills the objects from $1E down to 4 with pieces flying out, each from a table of four bytes: its X
 * place (and, less $80 and doubled, its X speed), its Y place, the high byte of its Y speed and its frame; the low
 * byte of the Y speed is random. Each is kind 8 with sprite set 3.
 */
static void scatter_debris(void)
{
    unsigned piece;

    for (piece = 0; piece < DEBRIS_PIECES; piece++) {
        unsigned object = DEBRIS_FIRST - piece;
        Object *o;
        DebrisPiece p = menu_debris(piece);
        int speed = 2 * (int8_t)(uint8_t)(p.x - 0x80);

        object_clear(object);
        o = &g.objects[object];
        o->x = (uint32_t)p.x << 8;      /* object_clear above: screens and fractions 0 */
        o->vx = (int16_t)speed;
        o->y = (uint32_t)p.y << 8;
        o->vy = (int16_t)(p.y_speed * 0x100 + next_random(&g.random));     /* whole pixels, plus a random fraction */
        o->frame = p.frame;
        o->sprite_set = SCENE_SPRITES;
        o->kind = KIND_DEBRIS;
    }
}

/*
 * @routine 00C2:385 BreakApartOnFrame
 * WHAT IT DOES: Kind 7: on its first frame sets sprite set 3; then steps frame list 2, and when the frame reaches $0D
 * starts script 8 on script slot 1 and scatters the debris; when the list ends it goes on.
 */
static void kind_7(unsigned object)
{
    Object *o = &g.objects[object];
    FrameStep step;

    if (o->state == 0) {
        o->sprite_set = SCENE_SPRITES;
        o->state++;
    } else if (o->state == 1) {
        step = object_frame_list(object, 2);
        if (step == FRAME_LIST_ENDED) {
            o->state++;
        } else if (step == FRAME_CHANGED && o->frame == 0x0D) {
            script_slot_start(1, 1, 8);
            scatter_debris();
        }
    }
}

/*
 * @routine 00C2:46A FallAndClear
 * WHAT IT DOES: Kind 8: after its first frame the object moves by its speed, its Y speed grows by $20 a frame, and
 * once it is below the screen's middle (Y high above 0 and Y low from $80) it is cleared.
 */
static void kind_8(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->state++;
        return;
    }
    object_apply_velocity(object);
    o->vy = (int16_t)(o->vy + 0x20);
    if ((object_y_screen(o) & 0x80) || object_y_screen(o) == 0)
        return;
    if (object_px_y_in_screen(o) >= 0x80)
        object_clear(object);
}

/* The scroll's Y low byte down by two, its high byte cleared; true when it reaches 0. */
static bool scroll_down_two(void)
{
    g.scroll_y[SCROLL_LAYER] = scroll_with_px(g.scroll_y[SCROLL_LAYER], (uint8_t)(scroll_px_in_screen(g.scroll_y[SCROLL_LAYER]) - 2));      /* the high byte is cleared, the low byte wraps alone */
    return scroll_px(g.scroll_y[SCROLL_LAYER]) == 0;
}

/*
 * @routine 00C2:495 IntroSceneObject
 * WHAT IT DOES: Kind 9, five states: starts script 11 on script slot 2 and script 6 on script slot 1 and swaps two
 * script slots' scripts, then rises, steps frame list 3, and eases the scroll in two stages by two a frame.
 */
static void kind_9(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0: {
        uint8_t first;

        o->state++;
        o->vy = -0x100;         /* state 0, the first frame after the place command emptied the object: its speed was 0 */
        o->frame = 0x2F;
        o->sprite_set = SCENE_SPRITES;
        g.scroll_x[SCROLL_LAYER] = (g.scroll_x[SCROLL_LAYER] + 0x10000u) & OBJ_POS_MASK;
        g.scroll_y[SCROLL_LAYER] = (g.scroll_y[SCROLL_LAYER] + 0x10000u) & OBJ_POS_MASK;
        script_slot_start(2, 1, 0x0B);
        script_slot_start(1, 4, 6);
        first = g.script_slots[2].script;
        g.script_slots[2].script = g.script_slots[0].script;
        g.script_slots[0].script = first;
        break;
    }
    case 1:
        object_apply_velocity(object);
        if (!(object_px_y_in_screen(o) & 0x80))
            o->state++;
        break;
    case 2:
        if (object_frame_list(object, 3) == FRAME_LIST_ENDED)
            o->state++;
        break;
    case 3:
        object_apply_velocity(object);
        if (scroll_down_two()) {
            g.scroll_x[SCROLL_LAYER] = (g.scroll_x[SCROLL_LAYER] - 0x10000u) & OBJ_POS_MASK;
            g.scroll_y[SCROLL_LAYER] = (g.scroll_y[SCROLL_LAYER] + 0x10000u) & OBJ_POS_MASK;
            o->state++;
        }
        break;
    case 4:
        object_apply_velocity(object);
        if (scroll_down_two())
            o->state++;
        break;
    default:
        break;
    }
}

/*
 * @routine 00C2:51C RiseAndFallObject
 * WHAT IT DOES: Kind 10, five stages: shows sprite set 3 and moves the scroll in, waits $10 frames, steps frame list
 * 4 and then 5 (setting a cue: object $1E becomes kind $0B), and from then on steps list 6 and moves the object until
 * it is above the screen, when it is cleared.
 */
static void kind_10(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        o->sprite_set = SCENE_SPRITES;
        g.scroll_x[SCROLL_LAYER] = (g.scroll_x[SCROLL_LAYER] + 0x10000u) & OBJ_POS_MASK;
        o->vy = -0x100;         /* state 0, the first frame after the place command emptied the object: its speed was 0 */
        SCENE_TIMER(o) = 0x10;
        o->state++;
        break;
    case 1:
        if (--SCENE_TIMER(o) != 0)
            return;
        SCENE_TIMER(o) = 4;
        /* scene $1160: X's low byte is never written, 0 since the clear, so clearing the screen byte leaves pixel 0 */
        g.scroll_x[SCROLL_LAYER] = scroll_with_px(g.scroll_x[SCROLL_LAYER], 0);
        o->state++;
        break;
    case 2:
        if (object_frame_list(object, 4) == FRAME_LIST_ENDED)
            o->state++;
        break;
    case 3:
        if (object_frame_list(object, 5) != FRAME_LIST_ENDED)
            return;
        if (--SCENE_TIMER(o) != 0)
            return;
        g.objects[0x1E].kind = KIND_DRIFT;
        o->state++;
        break;
    default:
        object_frame_list(object, 6);
        object_apply_velocity(object);
        if (object_y_screen(o) & 0x80)
            object_clear(object);
        break;
    }
}

/*
 * @routine 00C2:581 DriftAndClearObject
 * WHAT IT DOES: Kind 11: on its first frame it sets a slow rightward speed; after that it steps frame list 6 (7 once
 * it is past $50 down), moves, slows its upward speed by 4 a frame, and clears itself once above the screen.
 */
static void kind_11(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        /* Proof: kind 11 is reached only from kind 10's cue, in scene $1160, where command 0 cleared every object and command 4
           placed object $1E (a place empties it: speed 0) at $1160; nothing writes its speed before this (the debris of
           scene $0DF0 is gone with that scene's clear). So the speed is 0 + $100 with its low byte $40: $0140. */
        o->vx = 0x0140;
        o->state++;
        return;
    }
    object_frame_list(object, object_px_y_in_screen(o) >= 0x50 ? 7 : 6);
    object_apply_velocity(object);
    o->vy = (int16_t)(o->vy - 4);
    if (object_y_screen(o) & 0x80)
        object_clear(object);
}

/*
 * @routine 00C2:5BB SplitScreenObject
 * WHAT IT DOES: Kind 12, four states: starts a raster effect and the two halves of the scene (objects $10 and $11)
 * drifting apart, waits for them, then moves both, counts the effect and the scroll down, clears both and moves the
 * scroll, and last counts the scroll out.
 */
static void kind_12(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        o->state++;
        g.objects[0x10].vx = (int16_t)(g.objects[0x10].vx - 0x100);
        g.objects[0x11].vx = (int16_t)(g.objects[0x11].vx + 0x100);
        SCENE_TIMER(o) = 0x40;
        g.raster_effect = 0x12;
        g.raster_arg = 0;
        g.scroll_y[2] = scroll_with_px(g.scroll_y[2], 0x38);
        g.scroll_x[SCROLL_LAYER] = (g.scroll_x[SCROLL_LAYER] + 0x10000u) & OBJ_POS_MASK;
        g.scroll_y[SCROLL_LAYER] = scroll_with_px(g.scroll_y[SCROLL_LAYER], 0x68);      /* scene $14A0: Y and entry 2 are 0 whole from the clear and nothing else writes them */
        break;
    case 1:
        if (--SCENE_TIMER(o) == 0)
            o->state++;
        break;
    case 2:
        object_apply_velocity(0x10);
        object_apply_velocity(0x11);
        if (g.raster_effect != 0) {
            g.scroll_y[2] = scroll_with_px(g.scroll_y[2], (uint16_t)(scroll_px(g.scroll_y[2]) - 1));        /* from 0x38, stops at 0 with the effect: no wrap */
            if (scroll_px(g.scroll_y[2]) == 0)
                g.raster_effect = 0;
        }
        {}
        g.scroll_y[SCROLL_LAYER] = scroll_with_px(g.scroll_y[SCROLL_LAYER], (uint16_t)(scroll_px(g.scroll_y[SCROLL_LAYER]) - 1));      /* 0x68 down to 0, screen 0: no wrap */
        if (scroll_px(g.scroll_y[SCROLL_LAYER]) != 0)
            return;
        object_clear(0x10);
        object_clear(0x11);
        g.scroll_x[SCROLL_LAYER] = scroll_with_px(g.scroll_x[SCROLL_LAYER], 0);        /* X was 0x100 (low byte never written): pixel 0 */
        g.scroll_y[SCROLL_LAYER] = (g.scroll_y[SCROLL_LAYER] + 0x10000u) & OBJ_POS_MASK;
        o->state++;
        break;
    case 3:
        /* the screen byte cleared and the low byte down one: the pixel is the low byte alone (Y was 0x100, low 0, so the first frame gives 0xFF) */
        g.scroll_y[SCROLL_LAYER] = scroll_with_px(g.scroll_y[SCROLL_LAYER], (uint8_t)(scroll_px_in_screen(g.scroll_y[SCROLL_LAYER]) - 1));
        if (scroll_px(g.scroll_y[SCROLL_LAYER]) == 0)
            o->state++;
        break;
    default:
        break;
    }
}

/* The end the flings' states share: eight frames of waiting, then the next state. */
static void wait_eight_then_advance(Object *o)
{
    SCENE_TIMER(o) = 8;
    o->state++;
}

/*
 * @routine 00C2:634 FlingObjectRight
 * @routine 00C2:686 FlingObjectLeft
 * WHAT IT DOES: Kinds 15 and 16: the object shows sprite set 3 with a sideways speed (right: $70; left: $FF90), then
 * moves while stepping frame list $0A and then $0B (left: $0C) in turn, flicks its speed to a hard upward one, and
 * ends on list $0D. Each list's end counts the wait down to 0 before the next.
 */
static void fling(unsigned object, bool left)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        o->sprite_set = SCENE_SPRITES;
        if (left) {
            o->vx = (int16_t)0xFF90;        /* state 0 of an object the place command emptied: the speed was 0 */
        } else {
            o->vx = 0x0070;
        }
        wait_eight_then_advance(o);
        break;
    case 1:
        object_apply_velocity(object);
        if (object_frame_list(object, 0x0A) != FRAME_LIST_ENDED || --SCENE_TIMER(o) != 0)
            return;
        o->vy = (int16_t)0xFFB0;        /* the speed's Y was 0 until now (nothing else sets it): $B0 less $100 */
        wait_eight_then_advance(o);
        break;
    case 2:
        object_apply_velocity(object);
        if (object_frame_list(object, left ? 0x0C : 0x0B) != FRAME_LIST_ENDED || --SCENE_TIMER(o) != 0)
            return;
        o->vx = left ? -1 : 1;          /* the X speed was $FF90 or $0070 (state 0, unchanged since): its high byte, $FF or 0, with the new low byte */
        o->vy = (int16_t)0xFFFF;
        wait_eight_then_advance(o);
        break;
    default:
        object_frame_list(object, 0x0D);
        break;
    }
}

static void kind_15(unsigned object) { fling(object, false); }
static void kind_16(unsigned object) { fling(object, true); }

/* Kind 1: the glyph objects (glyph_objects.c). Kind 20 names an address inside another routine's code: nothing
   places it, and it is not converted. */
static void kind_1(unsigned object)
{
    glyph_object_step(object);
}

static void kind_20(unsigned object)
{
    (void)object;
    menu_unconverted("the glyph object of scene object kind 20");
}

/*
 * @routine 00C2:17A DispatchSceneObject
 * @routine 00C2:16B StepSceneObjects
 * WHAT IT DOES: Runs every scene object that has a kind: a loop over the 88 slots, each with a kind sent to the
 * handler its kind names (kind 1 first).
 */
void scene_objects_step(void)
{
    static void (*const handlers[KINDS])(unsigned) = {
        kind_1, play_frame_list_once, slide_for_count, kind_4, kind_5, kind_6, kind_7, kind_8, kind_9, kind_10,
        kind_11, kind_12, kind_13, kind_14, kind_15, kind_16, kind_17, kind_18, kind_19, kind_20
    };
    unsigned slot;

    for (slot = 0; slot < OBJECT_SLOTS; slot++) {
        unsigned kind = g.objects[slot].kind;

        if (kind == 0)
            continue;
        if (kind <= KINDS)
            handlers[kind - 1](slot);
        else
            menu_unconverted("a scene object kind past the table");
    }
}

/*
 * @routine 00C1:009 SceneObjectsEntry
 * WHAT IT DOES: Entry 3: one frame of the scene's objects.
 * WAITS: no.
 */
WaitRun scene_objects_frame(void)
{
    scene_objects_step();
    return WAIT_DONE;
}
