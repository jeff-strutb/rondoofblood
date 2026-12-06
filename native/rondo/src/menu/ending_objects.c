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
    CHANNEL_KIND_2 = 2,
    CHANNEL_KIND_3 = 3,
    SCRIPT_KIND_1 = 1,
    SCRIPT_CHANNEL = 7,                 /* the list channel and the script slot these objects start their own on */
    SPRITE_SET = 3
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

/* THE ENDING'S SCROLL ENTRIES, TRACED. Nothing writes a fraction in the ending, so a scroll entry is its 16-bit pixel; every write
   below is a whole pixel. Every command 0 of the script (one starts each scene: $0000, $00B0, $0240, $03C0, $04E0, $05E8, $0610, $0638,
   $0660, $0710, $07E0, $0820, $08A0, $0A00, $0A50, $0AF0, $0B90, $0BD0, $0C70, $0CB0) clears the whole scroll block to zero (screen_clear,
   then the block again, 010D:090), so each scene's kinds start from every slot 0 and the pixels below are counted from there:
     $0000 drop_and_bounce: bands $002F, $00AF; $00B0 squeeze: Y1 $012F (the screen counted on), the others screen 0;
     $03C0 hold_then_script_19: $002F, $00BF; $04E0 scroll_up: Y1 $010F then down to $002F, X2 $0100; $0660 scroll_down: Y1 0 up to $001F,
     Y0 $0100, X2 $0100; $0710 run_up: X0 0 to $80; $07E0 window B; $0820 clear_after_scroll_y/x: Y0, X0 $0100; $08A0 scroll_by_state:
     window $000F/$006F, X2 $01FF to $0180, split $010F/$016F, on $016F and X2 $0100; $0A00 right_6: X0 low byte round, Y0 $0100, X0 $0100;
     $0A50 steps: X0 $0100 and Y0 $0100, then $00F8 and Y0 0, Y0 $0100; $0AF0 steps window; $0BD0 pull: X0 $0080 to 0; $0C70 window A;
     $0CB0 credits: X0 $0100, Y0 $01FF.
   Slots 3 and 4 never have a screen. */
/* The raster effect $13 and the whole pixel Y of the scroll's four bands: slots 1, 5, 2 and 6 (the callers' values come from the
   trace above). */
void ending_set_bands(uint16_t a, uint16_t c, uint16_t b, uint16_t d)
{
    g.raster_effect = BANDS_EFFECT;
    g.scroll_y[BAND_C] = scroll_with_px(g.scroll_y[BAND_C], c);
    g.scroll_y[BAND_A] = scroll_with_px(g.scroll_y[BAND_A], a);
    g.scroll_y[BAND_D] = scroll_with_px(g.scroll_y[BAND_D], d);
    g.scroll_y[BAND_B] = scroll_with_px(g.scroll_y[BAND_B], b);
}

/*
 * @routine 010E:0EF EndingScrollSlots
 * WHAT IT DOES: Moves scroll slots 3 and 4 on: 4 added to the low X of slot 3, 8 to the low X of slot 4.
 * Slots 3 and 4 never have a screen (nothing else writes them), so the pixel wraps within 0 to $FF as the low byte did.
 */
static void scroll_slots(void)
{
    g.scroll_x[SLOT_SLOW] = scroll_with_px(g.scroll_x[SLOT_SLOW], (uint8_t)(scroll_px(g.scroll_x[SLOT_SLOW]) + 4));
    g.scroll_x[SLOT_FAST] = scroll_with_px(g.scroll_x[SLOT_FAST], (uint8_t)(scroll_px(g.scroll_x[SLOT_FAST]) + 8));
}

/*
 * @routine 010D:2DC EndingClearAfterScrollX
 * WHAT IT DOES: Counts the first scroll's X high byte up and empties the object.
 */
static void clear_after_scroll_x(unsigned object)
{
    g.scroll_x[SCROLL_FIRST] = (g.scroll_x[SCROLL_FIRST] + 0x10000u) & OBJ_POS_MASK;
    object_clear(object);
}

/*
 * @routine 010D:2E2 EndingClearAfterScrollY
 * WHAT IT DOES: Counts the first scroll's Y high byte up and empties the object.
 */
static void clear_after_scroll_y(unsigned object)
{
    g.scroll_y[SCROLL_FIRST] = (g.scroll_y[SCROLL_FIRST] + 0x10000u) & OBJ_POS_MASK;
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
    /* X slot 0 is 0 at script time $710 (scene start) and goes only from 0 to $80, screen 0 */
    g.scroll_x[SCROLL_FIRST] = scroll_with_px(g.scroll_x[SCROLL_FIRST], (uint16_t)(scroll_px(g.scroll_x[SCROLL_FIRST]) + 1));
    if (scroll_px(g.scroll_x[SCROLL_FIRST]) == 0x80)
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
        /* at script time $BD0 (scene start) X slot 0 is $0000 */
        g.scroll_x[SCROLL_FIRST] = scroll_with_px(g.scroll_x[SCROLL_FIRST], 0x0080);
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    object_set_px_x(&g.objects[1], (uint16_t)(object_px_x(&g.objects[1]) - 1));
    /* object 2 was placed at X $DC at $BD0 and this runs $80 frames: it ends at $5C, so the low byte never borrows */
    g.objects[2].x -= 0x100;
    object_set_px_x(&g.objects[3], (uint16_t)(object_px_x(&g.objects[3]) - 1));
    /* the slot goes from $0080 down to 0 without a borrow */
    g.scroll_x[SCROLL_FIRST] = scroll_with_px(g.scroll_x[SCROLL_FIRST], (uint16_t)(scroll_px(g.scroll_x[SCROLL_FIRST]) - 1));
    if (scroll_px(g.scroll_x[SCROLL_FIRST]) == 0)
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
    /* script time $C70 (scene start): every scroll slot is 0 */
    ending_set_bands(0x001F, 0x001F, 0x00BF, 0x00BF);
    o->state++;
}

static void scroll_window_b(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state != 0)
        return;
    /* script time $7E0: the scene's command 0 cleared every scroll slot, so every screen is 0 */
    ending_set_bands(0x0027, 0x0027, 0x00C7, 0x00C7);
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

    /* script time $8A0 (scene start): every scroll slot is 0 */
    ending_set_bands(0x000F, 0x000F, 0x006F, 0x006F);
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
        /* script time $AF0 (scene start): every scroll slot is 0 */
        ending_set_bands(0x001F, 0x001F, 0x00AF, 0x00AF);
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
        /* slot 1's X has screen 0 and low byte 0 (nothing else writes it): 4 a frame, and the wrap of the low byte to 0 counts
           the screen up, which is the whole pixel reaching $0100 */
        g.scroll_x[BAND_A] = scroll_with_px(g.scroll_x[BAND_A], (uint16_t)(scroll_px(g.scroll_x[BAND_A]) + 4));
        if ((scroll_px(g.scroll_x[BAND_A]) & 0xFF) != 0)
            return;
        g.objects[0].state++;
        o->state++;
        break;
    default:
        break;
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
    g.objects[3].x += 2u << 8;      /* object 3 was placed at X $4E at $8A0: $50, no carry */
    /* slot 2's X is 0 (scene $8A0 start; nothing in it wrote X slot 2 before this): the screen counted on and the low byte down one
       (it borrows from 0 within its byte, the screen already counted) is $01FF */
    g.scroll_x[BAND_B] = scroll_with_px(g.scroll_x[BAND_B], 0x01FF);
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
    uint8_t low = (uint8_t)(scroll_px(g.scroll_x[BAND_B]) - 4);

    /* slot 2's X is $01FF coming in and its low byte goes down by 4 while it stays $80 or more: the pixel $01FF to $0183, no borrow */
    if (low >= 0x80) {
        g.scroll_x[BAND_B] = scroll_with_px(g.scroll_x[BAND_B], (uint16_t)(scroll_px(g.scroll_x[BAND_B]) - 4));
        return;
    }
    g.scroll_y[BAND_D] = (g.scroll_y[BAND_D] + 0x10000u) & OBJ_POS_MASK;
    SCENE_TIMER(o) = 0x30;
    g.objects[4].state++;
    script_slot_start(SCRIPT_CHANNEL, SCRIPT_KIND_1, 0x17);
    o->state++;
    g.scroll_x[BAND_B] = scroll_with_px(g.scroll_x[BAND_B], 0x0180);     /* screen 1, low byte $80 */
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
    /* slot 6 is $016F (the window's $6F and one screen up from the slide): its screen cleared is $006F; slots 1 and 2 are $000F and
       $006F (the window): one screen on is $010F and $016F, and slot 2's low byte $6F is what it already holds */
    g.scroll_y[BAND_D] = scroll_with_px(g.scroll_y[BAND_D], 0x006F);
    g.scroll_y[BAND_A] = scroll_with_px(g.scroll_y[BAND_A], 0x010F);
    g.scroll_y[BAND_B] = scroll_with_px(g.scroll_y[BAND_B], 0x016F);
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
    g.scroll_y[BAND_D] = (g.scroll_y[BAND_D] + 0x10000u) & OBJ_POS_MASK;
    g.scroll_x[BAND_B] = (g.scroll_x[BAND_B] + 0x10000u) & OBJ_POS_MASK;
    g.objects[6].state++;
    o->state++;
}

/*
 * @routine 010D:528 EndingScrollByState
 * @routine 010D:5F2 EndingNothing (state 6, the last word of the table: a bare return)
 * WHAT IT DOES: Goes to the step the object's state names (the overlay's table of seven): 0 the window's hold, 1 the start
 * of list 3, 2 the start of script $18, 3 the slide, 4 the split of the scrolls, 5 the scrolls on, 6 nothing. The table has
 * no word past the seventh.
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
    default:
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
    /* Script time $A00 is the start of a scene: slot 0's X is 0 and its Y is 0. The low byte goes round with no screen (the pixel stays
       within 0 to $FF), and the carry that ends a state is the low byte's: the first state's counts Y's screen up, the second's
       counts X's screen up and clears its low byte (the pixel is $0100). */
    total = (unsigned)scroll_px(g.scroll_x[SCROLL_FIRST]) + 6;
    g.scroll_x[SCROLL_FIRST] = scroll_with_px(g.scroll_x[SCROLL_FIRST], (uint8_t)total);
    if (o->state == 1)
        g.scroll_x[SCROLL_FIRST] = scroll_with_px(g.scroll_x[SCROLL_FIRST], (uint8_t)(scroll_px(g.scroll_x[SCROLL_FIRST]) + 1));
    if (total <= 0xFF)
        return;
    if (o->state == 0)
        g.scroll_y[SCROLL_FIRST] = (g.scroll_y[SCROLL_FIRST] + 0x10000u) & OBJ_POS_MASK;
    else
        g.scroll_x[SCROLL_FIRST] = scroll_with_px(g.scroll_x[SCROLL_FIRST], 0x0100);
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
        /* script time $4E0 (scene start): every slot is 0, so slot 1 is low byte $0F with its screen counted on: $010F; slots 5 and 6 have screen 0 */
        g.scroll_y[BAND_A] = scroll_with_px(g.scroll_y[BAND_A], 0x010F);
        g.scroll_y[BAND_C] = scroll_with_px(g.scroll_y[BAND_C], 0x002F);
        g.scroll_y[BAND_D] = scroll_with_px(g.scroll_y[BAND_D], 0x00BF);
        g.scroll_x[BAND_B] = (g.scroll_x[BAND_B] + 0x10000u) & OBJ_POS_MASK;
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    /* slot 1 goes from $010F down to $002F: the low byte's wrap past 0 with the screen counted down is the 16-bit step down, and the
       low byte first reaches $2F at $002F (the start $010F is below $012F) */
    g.scroll_y[BAND_A] = scroll_with_px(g.scroll_y[BAND_A], (uint16_t)(scroll_px(g.scroll_y[BAND_A]) - 1));
    if (scroll_px(g.scroll_y[BAND_A]) == 0x002F)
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
        /* script time $660 (scene start): every slot is 0, so slot 1 is just its low byte 0; slots 5 and 6 have screen 0 */
        g.scroll_y[BAND_C] = scroll_with_px(g.scroll_y[BAND_C], 0x001F);
        g.scroll_y[BAND_A] = scroll_with_px(g.scroll_y[BAND_A], 0x0000);
        g.scroll_y[SCROLL_FIRST] = (g.scroll_y[SCROLL_FIRST] + 0x10000u) & OBJ_POS_MASK;
        g.scroll_y[BAND_D] = scroll_with_px(g.scroll_y[BAND_D], 0x00BF);
        g.scroll_x[BAND_B] = (g.scroll_x[BAND_B] + 0x10000u) & OBJ_POS_MASK;
        o->state++;
        return;
    }
    if (o->state == 1) {
        if ((g.frame_tick & 1) == 0)
            return;
        /* slot 1 goes 0 up to $001F (no wrap); objects 1 and 2 were placed at Y $6F and $8F and move up 31 times: no borrow */
        g.scroll_y[BAND_A] = scroll_with_px(g.scroll_y[BAND_A], (uint16_t)(scroll_px(g.scroll_y[BAND_A]) + 1));
        g.objects[object + 1].y -= 0x100;
        g.objects[object + 2].y -= 0x100;
        if (scroll_px(g.scroll_y[BAND_A]) == 0x001F) {
            o->state++;
            g.objects[object + 2].frame = 0;
        }
        return;
    }
    (void)ending_play_list(object + 1, 0x0B);
}

/*
 * @routine 010D:5FB EndingScrollSteps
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
        g.scroll_x[SCROLL_FIRST] = (g.scroll_x[SCROLL_FIRST] + 0x10000u) & OBJ_POS_MASK;
        g.scroll_y[SCROLL_FIRST] = (g.scroll_y[SCROLL_FIRST] + 0x10000u) & OBJ_POS_MASK;
        o->state++;
        break;
    case 1:
        /* X slot 0 is $0100 (state 0 counted the screen on, low byte 0): 8 off the low byte is $F8, the byte the state waits for at
           once, and its screen cleared is $00F8 */
        g.scroll_x[SCROLL_FIRST] = scroll_with_px(g.scroll_x[SCROLL_FIRST], 0x00F8);
        o->state++;
        break;
    case 2:
    case 3:
        /* X slot 0 is on screen 0 here and its low byte goes round: 8 down, wrapping within 0 to $FF, until it is $F8 again */
        g.scroll_x[SCROLL_FIRST] = scroll_with_px(g.scroll_x[SCROLL_FIRST], (uint8_t)(scroll_px(g.scroll_x[SCROLL_FIRST]) - 8));
        if (scroll_px(g.scroll_x[SCROLL_FIRST]) != 0xF8)
            return;
        if (o->state == 2) {
            /* Y slot 0 is $0100 coming in (state 0 counted its screen up; its low byte is 0 since the scene's clear); its screen
               cleared is $0000 */
            g.scroll_y[SCROLL_FIRST] = scroll_with_px(g.scroll_y[SCROLL_FIRST], 0x0000);
            list_channel_start((uint8_t)object, CHANNEL_KIND_2, 0x0D);
        } else {
            g.scroll_y[SCROLL_FIRST] = (g.scroll_y[SCROLL_FIRST] + 0x10000u) & OBJ_POS_MASK;
        }
        o->state++;
        break;
    case 4: {
        object_set_px_x(&g.objects[1], (uint16_t)(object_px_x(&g.objects[1]) + 0x10));
        /* from $00F8 down to 0 in steps of 8: no wrap */
        g.scroll_x[SCROLL_FIRST] = scroll_with_px(g.scroll_x[SCROLL_FIRST], (uint16_t)(scroll_px(g.scroll_x[SCROLL_FIRST]) - 8));
        if (scroll_px(g.scroll_x[SCROLL_FIRST]) == 0)
            o->state++;
        break;
    }
    default:
        break;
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
        /* script time $3C0: the scene's command 0 cleared every scroll slot, so every screen is 0 */
        ending_set_bands(0x002F, 0x002F, 0x00BF, 0x00BF);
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
        /* script time $B0: the bounce left every Y slot on screen 0 with slot 1 at $2F (the +1 below makes slot 1's screen 1) */
        g.scroll_y[BAND_A] = scroll_with_px(g.scroll_y[BAND_A], 0x012F);
        g.scroll_y[BAND_C] = scroll_with_px(g.scroll_y[BAND_C], 0x002F);
        g.scroll_y[BAND_B] = scroll_with_px(g.scroll_y[BAND_B], 0x00BF);
        g.scroll_y[BAND_D] = scroll_with_px(g.scroll_y[BAND_D], 0x00BF);
        g.scroll_y[SCROLL_FIRST] = scroll_with_px(g.scroll_y[SCROLL_FIRST], 0x005F);
        g.scroll_y[SLOT_FAST] = scroll_with_px(g.scroll_y[SLOT_FAST], 0x00A7);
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
        /* slots 5 and 6 have screen 0 and move $2F up to $78 and $BF down to $76 (73 steps): no wrap */
        g.scroll_y[BAND_C] = scroll_with_px(g.scroll_y[BAND_C], (uint16_t)(scroll_px(g.scroll_y[BAND_C]) + 1));
        g.scroll_y[BAND_D] = scroll_with_px(g.scroll_y[BAND_D], (uint16_t)(scroll_px(g.scroll_y[BAND_D]) - 1));
        if (scroll_px(g.scroll_y[BAND_C]) == 0x78)
            o->state++;
        /* slot 1 takes slot 5's low byte on its own screen 1; slot 4 (screen 0) takes slot 6's */
        g.scroll_y[BAND_A] = scroll_with_px(g.scroll_y[BAND_A], (uint16_t)(0x0100 + scroll_px(g.scroll_y[BAND_C])));
        if (scroll_px(g.scroll_y[BAND_D]) >= 0xA7)
            g.scroll_y[SLOT_FAST] = scroll_with_px(g.scroll_y[SLOT_FAST], scroll_px(g.scroll_y[BAND_D]));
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
    if (kind < sizeof KINDS / sizeof KINDS[0] && KINDS[kind] != 0)
        KINDS[kind](object);
    else
        menu_unconverted("an object kind of the ending that has no code (kind 1, or past $20)");
}
