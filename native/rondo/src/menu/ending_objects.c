/*
 * ending_objects.c: the ending's objects that move the screen (the scroll and the raster bands) and play lists, and the
 * dispatch by kind (the record's menu/ending.c, sector $010D, $010E). An object keeps its steps in its state byte; its kind
 * picks the code. The objects that rise, fall, fly and scatter are in ending_credits.c.
 *
 * Several handlers hold: they count the object's hold (its SCENE_TIMER) down and, until it has run out, return at once.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/ending_tables.h"
#include "menu/ending.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/fault.h"
#include "system/state.h"

enum {
    BANDS_EFFECT = 0x13,
    SQUEEZE_EFFECT = 0x14,
    SCROLL_FIRST = 0,                   /* the scroll slot of the whole screen; 1 and 2 and 5 and 6 are the bands' */
    BAND_A = 1,
    BAND_B = 2,
    BAND_C = 5,
    BAND_D = 6,
    SLOT_SLOW = 3,                      /* the two slots the squeeze moves sideways */
    SLOT_FAST = 4,
    CHANNEL_KIND_2 = LIST_KIND_ONCE,
    CHANNEL_KIND_3 = LIST_KIND_COPIES,
    SCRIPT_KIND_1 = 1,
    SCRIPT_CHANNEL = 7,                 /* the list channel and the script slot these objects start their own on */
    SPRITE_SET = 3,
    ENDING_KINDS = 0x20                 /* the words of the original's kind table */
};

/*
 * @routine 010D:5F3 EndingHoldTimer
 * WHAT IT DOES: Counts the object's hold down. True while it has not run out: the handler that asked returns to its caller
 * (the original pulled its own return address to do it).
 */
bool ending_hold_running(unsigned object)
{
    return --SCENE_TIMER(&g.objects[object]) != 0;
}

/*
 * @routine 010E:1F6 EndingFrameList
 * WHAT IT DOES: Steps the object's animation along the ending's list `list` (the table at the overlay's data).
 */
FrameStep ending_play_list(unsigned object, unsigned list)
{
    return object_play_list(object, ending_frame_list(list));
}

/* The raster effect $13 and the Y place within its screen of the scroll's four bands: slots 1, 5, 2 and 6 (reference
   EndingScrollWindowA/B and the others: WR8 of SCROLL->y_lo only, the high bytes stay). */
void ending_set_bands(uint8_t a, uint8_t c, uint8_t b, uint8_t d)
{
    g.raster_effect = BANDS_EFFECT;
    g.scroll_y[BAND_C] = scroll_with_px_in_screen(g.scroll_y[BAND_C], c);
    g.scroll_y[BAND_A] = scroll_with_px_in_screen(g.scroll_y[BAND_A], a);
    g.scroll_y[BAND_D] = scroll_with_px_in_screen(g.scroll_y[BAND_D], d);
    g.scroll_y[BAND_B] = scroll_with_px_in_screen(g.scroll_y[BAND_B], b);
}

/*
 * @routine 010E:0EF EndingScrollSlots
 * WHAT IT DOES: Moves scroll slots 3 and 4 on: 4 added to the low X of slot 3, 8 to the low X of slot 4.
 * The low bytes add in the byte (reference EndingScrollSlots).
 */
static void scroll_slots(void)
{
    g.scroll_x[SLOT_SLOW] = scroll_add_px_in_screen(g.scroll_x[SLOT_SLOW], 4);
    g.scroll_x[SLOT_FAST] = scroll_add_px_in_screen(g.scroll_x[SLOT_FAST], 8);
}

/*
 * @routine 010D:2DC EndingClearAfterScrollX
 * WHAT IT DOES: Counts the first scroll's X high byte up and empties the object.
 */
static void clear_after_scroll_x(unsigned object)
{
    g.scroll_x[SCROLL_FIRST] = scroll_add_screen(g.scroll_x[SCROLL_FIRST], 1);
    object_clear(object);
}

/*
 * @routine 010D:2E2 EndingClearAfterScrollY
 * WHAT IT DOES: Counts the first scroll's Y high byte up and empties the object.
 */
static void clear_after_scroll_y(unsigned object)
{
    g.scroll_y[SCROLL_FIRST] = scroll_add_screen(g.scroll_y[SCROLL_FIRST], 1);
    object_clear(object);
}

/*
 * @routine 010D:405 EndingScrollRunUp
 * WHAT IT DOES: In its first state counts the first scroll's X low byte up each frame until it reaches $80, then goes on a
 * state.
 */
static void scroll_run_up(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state != 0)
        return;
    g.scroll_x[SCROLL_FIRST] = scroll_add_px_in_screen(g.scroll_x[SCROLL_FIRST], 1);
    if (scroll_px_in_screen(g.scroll_x[SCROLL_FIRST]) == 0x80)
        o->state++;
}

/*
 * @routine 010D:3CE EndingScrollPull
 * WHAT IT DOES: Two states: the first sets the first scroll's X low byte to $80; the second takes one off the X of objects 1,
 * 2 and 3 a frame (with the borrow into the high bytes of objects 1 and 3) and counts the scroll's X low byte down, going on a
 * state when it reaches 0.
 */
static void scroll_pull(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        g.scroll_x[SCROLL_FIRST] = scroll_with_px_in_screen(g.scroll_x[SCROLL_FIRST], 0x80);
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    object_set_px_x(&g.objects[1], (uint16_t)(object_px_x(&g.objects[1]) - 1));
    object_add_px_x_in_screen(&g.objects[2], -1);     /* object 2's low byte alone (reference EndingScrollPull: DEC OBJ->x_lo[2]) */
    object_set_px_x(&g.objects[3], (uint16_t)(object_px_x(&g.objects[3]) - 1));
    g.scroll_x[SCROLL_FIRST] = scroll_add_px_in_screen(g.scroll_x[SCROLL_FIRST], -1);
    if (scroll_px_in_screen(g.scroll_x[SCROLL_FIRST]) == 0)
        o->state++;
}

/* The animation handlers of three stages: the first shows sprite set 3 and moves on, the second waits a frame, the third
   plays a list of the ending's table until it ends. Returns true when the list has ended in this call. */
static bool play_list_stage(Object *o, unsigned object, unsigned list)
{
    switch (o->state) {
    case 0:
        o->sprite_set = SPRITE_SET;
        o->state++;
        return false;
    case 1:
        return false;
    default:
        return ending_play_list(object, list) == FRAME_LIST_ENDED;
    }
}

/*
 * @routine 010D:418 EndingPlayList10
 * WHAT IT DOES: Shows sprite set 3, waits a frame, then plays the ending's list $10 until it ends and goes on a state.
 */
static void play_list_10(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state <= 2 && play_list_stage(o, object, 0x10))
        o->state++;
}

/*
 * @routine 010D:4BE EndingPlayList0F
 * WHAT IT DOES: As EndingPlayList10, with the ending's list $0F.
 */
static void play_list_0f(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state <= 2 && play_list_stage(o, object, 0x0F))
        o->state++;
}

/*
 * @routine 010D:50C EndingPlayList0EThenClear
 * WHAT IT DOES: Shows sprite set 3, waits a frame, then plays the ending's list $0E until it ends and empties the object.
 */
static void play_list_0e_then_clear(unsigned object)
{
    Object *o = &g.objects[object];

    if (play_list_stage(o, object, 0x0E))
        object_clear(object);
}

/*
 * @routine 010D:484 EndingScrollWindowA
 * @routine 010D:4A1 EndingScrollWindowB
 * WHAT IT DOES: In its first state starts the raster effect $13 and sets scroll slots 1 and 5 to Y low `first` and 2 and 6 to
 * `second` ($1F and $BF for A, $27 and $C7 for B), then goes on a state.
 */
static void scroll_window_a(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state != 0)
        return;
    ending_set_bands(0x1F, 0x1F, 0xBF, 0xBF);
    o->state++;
}

static void scroll_window_b(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state != 0)
        return;
    ending_set_bands(0x27, 0x27, 0xC7, 0xC7);
    o->state++;
}

/*
 * @routine 010D:548 EndingScrollWindowHold
 * WHAT IT DOES: Starts the raster effect $13, sets scroll slots 1 and 5 to Y $0F and 2 and 6 to $6F, holds the object $40
 * frames and goes on a state.
 */
static void scroll_window_hold(unsigned object)
{
    Object *o = &g.objects[object];

    ending_set_bands(0x0F, 0x0F, 0x6F, 0x6F);
    SCENE_TIMER(o) = 0x40;
    o->state++;
}

/*
 * @routine 010D:438 EndingScrollWindowSteps
 * WHAT IT DOES: Four states: the first starts the raster effect $13, sets scroll slots 1 and 5 to Y $1F and 2 and 6 to $AF and
 * holds the object $20 frames; the second waits the hold out; the third goes on; the fourth moves scroll slot 1's X on by 4 a
 * frame and, when it wraps to 0, moves object 0 and scroll slot 1's X high byte and this object on a state.
 */
static void scroll_window_steps(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        ending_set_bands(0x1F, 0x1F, 0xAF, 0xAF);
        SCENE_TIMER(o) = 0x20;
        o->state++;
        break;
    case 1:
        if (ending_hold_running(object))
            return;
        o->state++;
        break;
    case 2:
        o->state++;
        break;
    case 3:
        /* the low byte adds 4 in the byte; when it wraps to 0 the screen is counted up (reference EndingScrollWindowSteps) */
        g.scroll_x[BAND_A] = scroll_add_px_in_screen(g.scroll_x[BAND_A], 4);
        if (scroll_px_in_screen(g.scroll_x[BAND_A]) != 0)
            return;
        g.scroll_x[BAND_A] = scroll_add_screen(g.scroll_x[BAND_A], 1);
        g.objects[0].state++;
        o->state++;
        break;
    default:
        break;          /* EndingScrollWindowSteps' last compare returns for a state past 3; state 3 goes on to 4 and stays there */
    }
}

/*
 * @routine 010D:565 EndingStartList3
 * WHAT IT DOES: Once its hold has run out starts list 0 on channel 7 as kind 3, holds the object $20 frames and goes on a state.
 */
static void start_list_3(unsigned object)
{
    Object *o = &g.objects[object];

    if (ending_hold_running(object))
        return;
    list_channel_start(SCRIPT_CHANNEL, CHANNEL_KIND_3, 0);
    SCENE_TIMER(o) = 0x20;
    o->state++;
}

/*
 * @routine 010D:579 EndingStartScript18
 * WHAT IT DOES: Once its hold has run out starts script $18 on slot 7 as kind 1 and moves object 2's frame, object 3's X
 * (two), scroll slot 2's X high byte and low byte, and the object's state on.
 */
static void start_script_18(unsigned object)
{
    Object *o = &g.objects[object];

    if (ending_hold_running(object))
        return;
    script_slot_start(SCRIPT_CHANNEL, SCRIPT_KIND_1, 0x18);
    g.objects[2].frame++;
    object_add_px_x_in_screen(&g.objects[3], 2);        /* two INCs of OBJ->x_lo[3] */
    g.scroll_x[BAND_B] = scroll_add_screen(g.scroll_x[BAND_B], 1);
    g.scroll_x[BAND_B] = scroll_add_px_in_screen(g.scroll_x[BAND_B], -1);
    o->state++;
}

/*
 * @routine 010D:598 EndingScrollSlide
 * WHAT IT DOES: Takes 4 off scroll slot 2's X low byte; while the result is $80 or more it is stored and nothing else
 * happens; below that it counts scroll slot 6's Y high byte up, holds the object $30 frames, counts object 4's state, starts
 * script $17 on slot 7 as kind 1, goes on a state and stores $80 in the slot.
 */
static void scroll_slide(unsigned object)
{
    Object *o = &g.objects[object];
    /* The low byte less 4 in the byte; the original keeps it while the byte is $80 or more (EndingScrollSlide: diff >= 0x80). */
    uint8_t low = (uint8_t)(scroll_px_in_screen(g.scroll_x[BAND_B]) - 4);

    if (low >= 0x80) {
        g.scroll_x[BAND_B] = scroll_with_px_in_screen(g.scroll_x[BAND_B], low);
        return;
    }
    g.scroll_y[BAND_D] = scroll_add_screen(g.scroll_y[BAND_D], 1);
    SCENE_TIMER(o) = 0x30;
    g.objects[4].state++;
    script_slot_start(SCRIPT_CHANNEL, SCRIPT_KIND_1, 0x17);
    o->state++;
    g.scroll_x[BAND_B] = scroll_with_px_in_screen(g.scroll_x[BAND_B], 0x80);
}

/*
 * @routine 010D:5BF EndingSplitScrolls
 * WHAT IT DOES: Once its hold has run out resets scroll slots 2 and 6 and moves slots 1 and 2's Y high bytes on, sets slot 2's
 * Y low byte to $6F, holds the object $20 frames and moves object 1 and this one to their next states.
 */
static void split_scrolls(unsigned object)
{
    Object *o = &g.objects[object];

    if (ending_hold_running(object))
        return;
    g.scroll_y[BAND_D] = scroll_with_screen(g.scroll_y[BAND_D], 0);
    g.scroll_y[BAND_A] = scroll_add_screen(g.scroll_y[BAND_A], 1);
    g.scroll_y[BAND_B] = scroll_add_screen(g.scroll_y[BAND_B], 1);
    g.scroll_y[BAND_B] = scroll_with_px_in_screen(g.scroll_y[BAND_B], 0x6F);
    g.scroll_x[BAND_B] = scroll_with_px(g.scroll_x[BAND_B], 0);
    SCENE_TIMER(o) = 0x20;
    g.objects[1].state++;
    o->state++;
}

/*
 * @routine 010D:5E2 EndingScrollsOn
 * WHAT IT DOES: Once its hold has run out counts scroll slot 6's Y high byte and slot 2's X high byte up, counts object 6's
 * state and moves this object on a state.
 */
static void scrolls_on(unsigned object)
{
    Object *o = &g.objects[object];

    if (ending_hold_running(object))
        return;
    g.scroll_y[BAND_D] = scroll_add_screen(g.scroll_y[BAND_D], 1);
    g.scroll_x[BAND_B] = scroll_add_screen(g.scroll_x[BAND_B], 1);
    g.objects[6].state++;
    o->state++;
}

/*
 * @routine 010D:528 EndingScrollByState
 * @routine 010D:5F2 EndingNothing (state 6, the last word of the table: a bare return)
 * WHAT IT DOES: Goes to the step the object's state names (the overlay's table of seven): 0 the window's hold, 1 the start
 * of list 3, 2 the start of script $18, 3 the slide, 4 the split of the scrolls, 5 the scrolls on, 6 nothing.
 */
static void scroll_by_state(unsigned object)
{
    switch (g.objects[object].state) {
    case 0:
        scroll_window_hold(object);
        break;
    case 1:
        start_list_3(object);
        break;
    case 2:
        start_script_18(object);
        break;
    case 3:
        scroll_slide(object);
        break;
    case 4:
        split_scrolls(object);
        break;
    case 5:
        scrolls_on(object);
        break;
    case 6:
        break;          /* 010D:5F2 EndingNothing: a bare return */
    default:
        /* The state table at 010D:853A: 7 words (0x8548 0x8565 0x8579 0x8598 0x85BF 0x85E2 0x85F2), then 0x13A9 0x4585, code bytes */
        fault("EndingScrollByState", "state", g.objects[object].state, 7);
        break;
    }
}

/*
 * @routine 010D:668 EndingScrollRight6
 * WHAT IT DOES: Two states: adds 6 to the first scroll's X low byte; in the first a carry counts the scroll's Y high byte up
 * and goes on a state; in the second the byte is counted up once more and a carry moves the X high byte on, clears the low
 * byte and goes on a state.
 */
static void scroll_right_6(unsigned object)
{
    Object *o = &g.objects[object];
    unsigned total;

    if (o->state > 1)
        return;
    /* The low byte adds 6 in the byte and the carry out of that add ends the state (reference EndingScrollRight6: `total <= 0xFF`
       returns); no whole-value form gives the same result, as the screens are counted by that carry alone. */
    total = (unsigned)scroll_px_in_screen(g.scroll_x[SCROLL_FIRST]) + 6;
    g.scroll_x[SCROLL_FIRST] = scroll_with_px_in_screen(g.scroll_x[SCROLL_FIRST], (uint8_t)total);
    if (o->state == 1)
        g.scroll_x[SCROLL_FIRST] = scroll_add_px_in_screen(g.scroll_x[SCROLL_FIRST], 1);
    if (total <= 0xFF)
        return;
    if (o->state == 0) {
        g.scroll_y[SCROLL_FIRST] = scroll_add_screen(g.scroll_y[SCROLL_FIRST], 1);
    } else {
        g.scroll_x[SCROLL_FIRST] = scroll_add_screen(g.scroll_x[SCROLL_FIRST], 1);
        g.scroll_x[SCROLL_FIRST] = scroll_with_px_in_screen(g.scroll_x[SCROLL_FIRST], 0);
    }
    o->state++;
}

/*
 * @routine 010D:6E3 EndingScrollUp
 * WHAT IT DOES: Two states: the first starts the raster effect $13 and sets scroll slots 1, 5 and 6 to Y $0F, $2F and $BF,
 * slot 1's Y high byte up by one and slot 2's X high byte up by one; the second counts slot 1's Y down (with the borrow) until
 * it is $2F and goes on a state.
 */
static void scroll_up(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        g.raster_effect = BANDS_EFFECT;
        g.scroll_y[BAND_A] = scroll_with_px_in_screen(g.scroll_y[BAND_A], 0x0F);
        g.scroll_y[BAND_A] = scroll_add_screen(g.scroll_y[BAND_A], 1);
        g.scroll_y[BAND_C] = scroll_with_px_in_screen(g.scroll_y[BAND_C], 0x2F);
        g.scroll_y[BAND_D] = scroll_with_px_in_screen(g.scroll_y[BAND_D], 0xBF);
        g.scroll_x[BAND_B] = scroll_add_screen(g.scroll_x[BAND_B], 1);
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    /* the low byte down one and, when it wraps to $FF, the screen down one: a step down of the whole pixel (reference EndingScrollUp) */
    g.scroll_y[BAND_A] = scroll_with_px(g.scroll_y[BAND_A], (uint16_t)(scroll_px(g.scroll_y[BAND_A]) - 1));
    if (scroll_px_in_screen(g.scroll_y[BAND_A]) == 0x2F)
        o->state++;
}

/*
 * @routine 010D:69A EndingScrollDown
 * WHAT IT DOES: Three states: the first starts the raster effect $13, sets scroll slots 5 and 6 to Y $1F and $BF, slot 1 to
 * $00, and counts slot 0's Y high byte and slot 2's X high byte up; the second, on odd frames, counts slot 1's Y up and the Y
 * low bytes of the two objects after this one down until slot 1's Y is $1F, then clears the frame of the object two on and
 * goes on a state; the third plays the ending's list $0B on the next object.
 */
static void scroll_down(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        g.raster_effect = BANDS_EFFECT;
        g.scroll_y[BAND_C] = scroll_with_px_in_screen(g.scroll_y[BAND_C], 0x1F);
        g.scroll_y[BAND_A] = scroll_with_px_in_screen(g.scroll_y[BAND_A], 0x00);
        g.scroll_y[SCROLL_FIRST] = scroll_add_screen(g.scroll_y[SCROLL_FIRST], 1);
        g.scroll_y[BAND_D] = scroll_with_px_in_screen(g.scroll_y[BAND_D], 0xBF);
        g.scroll_x[BAND_B] = scroll_add_screen(g.scroll_x[BAND_B], 1);
        o->state++;
        return;
    }
    if (o->state == 1) {
        if ((g.frame_tick & 1) == 0)
            return;
        g.scroll_y[BAND_A] = scroll_add_px_in_screen(g.scroll_y[BAND_A], 1);
        object_add_px_y_in_screen(&g.objects[object + 1], -1);      /* DEC OBJ->y_lo of the two objects after this one */
        object_add_px_y_in_screen(&g.objects[object + 2], -1);
        if (scroll_px_in_screen(g.scroll_y[BAND_A]) == 0x1F) {
            o->state++;
            g.objects[object + 2].frame = 0;
        }
        return;
    }
    (void)ending_play_list(object + 1, 0x0B);
}

/*
 * @routine 010D:5FB EndingScrollSteps
 * @routine 010D:65E EndingScrollBack8 (takes 8 off the first scroll's X low byte: the two scroll_add_px_in_screen(..., -8) below: states 1 to 3 and state 4)
 * WHAT IT DOES: Five states: the first counts the first scroll's X and Y high bytes up; the next three each take 8 off the
 * scroll's X low byte until it is $F8, then (first) clear its X high byte, (second) clear its Y high byte and start the
 * ending's list $0D on the channel of this object, (third) count its Y high byte up, and go on a state; the fifth adds $10 to
 * object 1's X (with the carry into its high byte) and takes 8 off the scroll's X low byte until it is 0.
 */
static void scroll_steps(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        g.scroll_x[SCROLL_FIRST] = scroll_add_screen(g.scroll_x[SCROLL_FIRST], 1);
        g.scroll_y[SCROLL_FIRST] = scroll_add_screen(g.scroll_y[SCROLL_FIRST], 1);
        o->state++;
        break;
    case 1:
    case 2:
    case 3:
        /* the low byte takes 8 off in the byte until it is $F8, then each state does its own step */
        g.scroll_x[SCROLL_FIRST] = scroll_add_px_in_screen(g.scroll_x[SCROLL_FIRST], -8);
        if (scroll_px_in_screen(g.scroll_x[SCROLL_FIRST]) != 0xF8)
            return;
        if (o->state == 1) {
            g.scroll_x[SCROLL_FIRST] = scroll_with_screen(g.scroll_x[SCROLL_FIRST], 0);
        } else if (o->state == 2) {
            g.scroll_y[SCROLL_FIRST] = scroll_with_screen(g.scroll_y[SCROLL_FIRST], 0);
            list_channel_start((uint8_t)object, CHANNEL_KIND_2, 0x0D);
        } else {
            g.scroll_y[SCROLL_FIRST] = scroll_add_screen(g.scroll_y[SCROLL_FIRST], 1);
        }
        o->state++;
        break;
    case 4:
        object_set_px_x(&g.objects[1], (uint16_t)(object_px_x(&g.objects[1]) + 0x10));      /* the add of $10 carries into the high byte */
        g.scroll_x[SCROLL_FIRST] = scroll_add_px_in_screen(g.scroll_x[SCROLL_FIRST], -8);
        if (scroll_px_in_screen(g.scroll_x[SCROLL_FIRST]) == 0)
            o->state++;
        break;
    default:
        break;          /* EndingScrollSteps' last compare returns for a state past 4 (state 4 goes on to 5 and stays there) */
    }
}

/*
 * @routine 010E:01D EndingHoldThenScript19
 * WHAT IT DOES: Two states: the first starts the raster effect $13, sets scroll slots 1 and 5 to Y $2F and 2 and 6 to $BF and
 * holds the object $40 frames; the second, once the hold has run out, starts script $19 on slot 7 as kind 1 and goes on a
 * state.
 */
static void hold_then_script_19(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        ending_set_bands(0x2F, 0x2F, 0xBF, 0xBF);
        SCENE_TIMER(o) = 0x40;
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    if (ending_hold_running(object))
        return;
    script_slot_start(SCRIPT_CHANNEL, SCRIPT_KIND_1, 0x19);
    o->state++;
}

/* The two link animations: show sprite set 3 on the first call, play a list and, when a frame changed to a non-zero
   picture, start script $0D on slot 1. */
static void link_animation(unsigned object, unsigned list)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->sprite_set = SPRITE_SET;
        o->state++;
    }
    if (ending_play_list(object, list) == FRAME_CHANGED && o->frame != 0)
        script_slot_start(1, SCRIPT_KIND_1, 0x0D);
}

/*
 * @routine 010E:053 EndingLinkAnimationA
 * WHAT IT DOES: Shows sprite set 3 and plays the ending's list 4; when a frame changes to a non-zero picture it starts script
 * $0D on slot 1 as kind 1.
 */
static void link_animation_a(unsigned object)
{
    link_animation(object, 4);
}

/*
 * @routine 010E:076 EndingLinkAnimationB
 * WHAT IT DOES: As EndingLinkAnimationA, with the ending's list 5.
 */
static void link_animation_b(unsigned object)
{
    link_animation(object, 5);
}

/*
 * @routine 010E:087 EndingScrollSqueeze
 * WHAT IT DOES: Four stages: the first starts the raster effect $14, sets the scroll's Y slots (1 and 5 to $2F, 2 and 6 to
 * $BF, 0 to $5F, 4 to $A7) and holds the object $40 frames; the second waits the hold out; the third moves scroll slots 3 and 4
 * on and, on odd frames, moves slots 5 and 6 towards each other until slot 5 is $78; after that slots 3 and 4 go on moving.
 */
static void scroll_squeeze(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        g.raster_effect = SQUEEZE_EFFECT;
        g.scroll_y[BAND_A] = scroll_add_screen(g.scroll_y[BAND_A], 1);
        g.scroll_y[BAND_A] = scroll_with_px_in_screen(g.scroll_y[BAND_A], 0x2F);
        g.scroll_y[BAND_C] = scroll_with_px_in_screen(g.scroll_y[BAND_C], 0x2F);
        g.scroll_y[BAND_B] = scroll_with_px_in_screen(g.scroll_y[BAND_B], 0xBF);
        g.scroll_y[BAND_D] = scroll_with_px_in_screen(g.scroll_y[BAND_D], 0xBF);
        g.scroll_y[SCROLL_FIRST] = scroll_with_px_in_screen(g.scroll_y[SCROLL_FIRST], 0x5F);
        g.scroll_y[SLOT_FAST] = scroll_with_px_in_screen(g.scroll_y[SLOT_FAST], 0xA7);
        SCENE_TIMER(o) = 0x40;
        o->state++;
        break;
    case 1:
        if (--SCENE_TIMER(o) == 0)
            o->state++;
        break;
    case 2:
        scroll_slots();
        if ((g.frame_tick & 1) == 0)
            return;
        g.scroll_y[BAND_C] = scroll_add_px_in_screen(g.scroll_y[BAND_C], 1);
        g.scroll_y[BAND_D] = scroll_add_px_in_screen(g.scroll_y[BAND_D], -1);
        if (scroll_px_in_screen(g.scroll_y[BAND_C]) == 0x78)
            o->state++;
        /* slot 1's low byte takes slot 5's, and slot 4's takes slot 6's while that is $A7 or more (reference EndingScrollSqueeze) */
        g.scroll_y[BAND_A] = scroll_with_px_in_screen(g.scroll_y[BAND_A], scroll_px_in_screen(g.scroll_y[BAND_C]));
        if (scroll_px_in_screen(g.scroll_y[BAND_D]) >= 0xA7)
            g.scroll_y[SLOT_FAST] = scroll_with_px_in_screen(g.scroll_y[SLOT_FAST], scroll_px_in_screen(g.scroll_y[BAND_D]));
        break;
    default:
        scroll_slots();
        break;
    }
}

/* The code of each kind, by kind number (the overlay's table, kind 1 first). Kind 1 has none: its word is zero. */
static void (*const KINDS[])(unsigned) = {
    0,
    0,
    ending_wait_for_list,               /* 2 */
    ending_fly_off,                     /* 3 */
    ending_drop_and_bounce,             /* 4 */
    scroll_squeeze,                     /* 5 */
    link_animation_a,                   /* 6 */
    link_animation_b,                   /* 7 */
    hold_then_script_19,                /* 8 */
    ending_rise_frame_31,               /* 9 */
    ending_rise_frame_32a,              /* $0A */
    ending_rise_with_list,              /* $0B */
    scroll_run_up,                      /* $0C */
    scroll_up,                          /* $0D */
    scroll_down,                        /* $0E */
    scroll_right_6,                     /* $0F */
    scroll_steps,                       /* $10 */
    scroll_by_state,                    /* $11 */
    play_list_0e_then_clear,            /* $12 */
    ending_rise_to_y40,                 /* $13 */
    play_list_0f,                       /* $14 */
    scroll_window_a,                    /* $15 */
    scroll_window_steps,                /* $16 */
    play_list_10,                       /* $17 */
    scroll_window_b,                    /* $18 */
    scroll_pull,                        /* $19 */
    ending_aim_at_place,                /* $1A */
    ending_piece_spawn,                 /* $1B */
    clear_after_scroll_y,               /* $1C */
    clear_after_scroll_x,               /* $1D */
    ending_falling_piece,               /* $1E */
    ending_credit_scroll_start,         /* $1F */
    ending_rise_frame_32b               /* $20 */
};

/*
 * @routine 010D:1E9 EndingDispatchKind
 * WHAT IT DOES: Sends an object to the code its kind names.
 */
void ending_object_step(unsigned kind, unsigned object)
{
    /* The kind table at 010D:81F9: 32 words, kind 1 first (0x0000 0x899C 0x89B2 0x8902 0x8887 0x8853 0x8876 0x881D 0x8720 0x8759 0x87A0
       0x8405 0x86E3 0x869A 0x8668 0x85FB 0x8528 0x850C 0x84DE 0x84BE 0x8484 0x8438 0x8418 0x84A1 0x83CE 0x836A 0x82E8 0x82E2 0x82DC
       0x8298 0x8239 0x87D6), then 0xA5DA 0x2932, which are not routine addresses. Kind 1's word is 0: no code. */
    if (kind > ENDING_KINDS) {
        fault("EndingDispatchKind", "kind", kind, ENDING_KINDS);
        return;
    }
    if (KINDS[kind] == 0) {
        fault("EndingDispatchKind", "kind whose table word is 0", kind, ENDING_KINDS);
        return;
    }
    KINDS[kind](object);
}
