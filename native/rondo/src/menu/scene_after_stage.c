/*
 * scene_after_stage.c: the object handlers the two cutscene overlays after a stage hold (scenes $58 and $59, scenes $5A and
 * $5B): the same code in each overlay at its own places, with the tables each overlay's own (data/scene_after_tables.h). They
 * run under the script engine (cutscene.c); the kinds each overlay gives them are in scene_58.c and scene_5a.c.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/scene_after_tables.h"
#include "math/math.h"
#include "menu/scene_after.h"
#include "object/object.h"
#include "system/channels.h"
#include "system/state.h"
#include "video/video.h"

enum {
    SLIDE_RUNNING = 1,                  /* the state in which a slide moves */
    LIST_FIRST = 0x0C,                  /* the first list a list cycle starts */
    LIST_CHANNEL = 0,
    LIST_KIND = 2,
    SHAKE_TICK_MASK = 0x07,
    SHAKE_INDEX_MASK = 0x18,
    SHAKE_INDEX_SHIFT = 3,
    CYCLE_SLOTS = 6,
    CYCLE_SPAWN_KIND = 1,               /* the text object */
    CYCLE_SPAWN_Y_HIGH = 1,
    CYCLE_SPAWN_Y_LOW = 0x70,
    SWING_OBJECT = 0x10,
    SWING_STATES = 5,
    SWING_FIRST_TURN = 0x40,            /* the X low an even state turns below, and an odd state at or past */
    SWING_SECOND_TURN = 0x80,
    PATTERN_WORDS = AFTER_PATTERN_BYTES / 2,
    SHOWN_OBJECT_A = 0x13,
    SHOWN_OBJECT_B = 0x11,
    SHOWN_OBJECT_C = 0x0F,
    SHOWN_ATTRIBUTE = 0x10,
    SPARKLE_SLOTS_MASK = 0x0F,
    SPARKLE_Y_MASK = 0x7F,
    SPARKLE_Y_HIGH = 0xFF,
    SPARKLE_FRAME_MASK = 0x0F,
    SPARKLE_SPRITE_SET = 3,
    SPARKLE_KIND_FALL = 8,
    SPARKLE_WAIT = 8,
    SPARKLE_GRAVITY = 0x40,
    LAYER_FIRST = 1
};

/*
 * @routine 267B:6A1 Scene58PlayListOnce
 * @routine 2703:5BC Scene5APlayListOnce
 * WHAT IT DOES: Plays the start argument's frame list once, then moves the object on a state unless the argument is
 * negative.
 */
void after_play_list_once(unsigned scene, unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state != 0)
        return;
    if (object_play_list(object, scene_after_frame_list(scene, o->start_arg)) != FRAME_LIST_ENDED)
        return;
    if ((o->start_arg & 0x80) == 0)
        o->state++;
}

/*
 * @routine 267B:6B7 Scene58Slide
 * @routine 2703:5D2 Scene5ASlide
 * WHAT IT DOES: Takes the speeds its start argument names, then moves for SCENE_TIMER frames and moves on a state.
 */
void after_slide(unsigned scene, unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->vx = scene_after_slide_speed(scene, 0, o->start_arg);
        o->vy = scene_after_slide_speed(scene, 1, o->start_arg);
        o->state++;
        return;
    }
    if (o->state != SLIDE_RUNNING)
        return;
    object_apply_velocity(object);
    if (--SCENE_TIMER(o) == 0)
        o->state++;
}

/*
 * @routine 267B:698 Scene58SlideThenList
 * @routine 2703:5B3 Scene5ASlideThenList
 * @routine 267B:713 Scene58FrameList
 * @routine 2703:62E Scene5AFrameList
 * WHAT IT DOES: The slide, then the object steps along the frame list AFTER_LIST names (in every state).
 */
void after_slide_then_list(unsigned scene, unsigned object)
{
    after_slide(scene, object);
    (void)object_play_list(object, scene_after_frame_list(scene, AFTER_LIST(&g.objects[object])));
}

/*
 * @routine 267B:63D Scene58CycleLists
 * @routine 2703:558 Scene5ACycleLists
 * WHAT IT DOES: Starts list channel 0 on the lists from $0D up to the one before `limit`, and then from $0C again, one every
 * `delay` frames (the first wait starts none: the first list started is $0D).
 */
void after_cycle_lists(unsigned object, unsigned delay, unsigned limit)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->state++;
        AFTER_LIST(o) = LIST_FIRST;
        SCENE_TIMER(o) = (uint8_t)delay;
        return;
    }
    if (--SCENE_TIMER(o) != 0)
        return;
    AFTER_LIST(o)++;
    if (AFTER_LIST(o) == limit)
        AFTER_LIST(o) = LIST_FIRST;
    list_channel_start(LIST_CHANNEL, LIST_KIND, AFTER_LIST(o));
    SCENE_TIMER(o) = (uint8_t)delay;
}

/*
 * @routine 267B:66B Scene58Shake
 * @routine 2703:586 Scene5AShake
 * WHAT IT DOES: Shakes the screen: every eighth frame the scroll's X high and Y high are set from the overlay's two tables of
 * four, by bits 3 and 4 of the frame count.
 */
void after_shake(unsigned scene, unsigned object)
{
    unsigned index;

    (void)object;
    if ((g.frame_tick & SHAKE_TICK_MASK) != 0)
        return;
    index = (g.frame_tick & SHAKE_INDEX_MASK) >> SHAKE_INDEX_SHIFT;
    /* Proof: X of entry 0 has no writer but this in scenes $58 and $5A (after_scroll_layers scrolls layers 1 and up; the quake kinds write
       Y), and begin's game_reset zeroed it, so its low byte is 0 and the screen from the table (0 or 1) is the whole pixel. Y keeps its
       low byte: scene $5A's jitter and quake kinds write it every frame, this writes the screen. */
    g.scroll_x[0] = scroll_with_px(g.scroll_x[0], (uint16_t)(scene_after_shake(scene, 0, index) << 8));
    g.scroll_y[0] = scroll_with_screen(g.scroll_y[0], scene_after_shake(scene, 1, index));
}

/*
 * @routine 267B:28B Scene58SpawnCycleA
 * @routine 267B:476 Scene58SpawnCycleB
 * @routine 2703:391 Scene5ASpawnCycle
 * WHAT IT DOES: Spawns the staff text in a cycle of six slots: each time its wait (CYCLE_WAIT) runs out, the next slot (CYCLE_PHASE
 * from 1 to 5 and then 0) is emptied and started as kind 1 at Y $170 with start argument CYCLE_PHASE and, as its TEXT_LINE, the
 * line the step table gives for this object's step (CYCLE_STEP); the step goes on, and the table's wait for it is the next
 * wait, or 0 to clear this object.
 */
void after_spawn_cycle(unsigned scene, AfterCycle cycle, unsigned object)
{
    Object *o = &g.objects[object];
    unsigned phase, slot, wait;

    if (o->state == 0) {
        CYCLE_WAIT(o)++;
        o->state++;
        return;
    }
    if (--CYCLE_WAIT(o) != 0)
        return;
    CYCLE_PHASE(o)++;
    if (CYCLE_PHASE(o) == CYCLE_SLOTS)
        CYCLE_PHASE(o) = 0;
    phase = CYCLE_PHASE(o);
    slot = scene_after_cycle_slot(scene, cycle, phase);
    object_clear(slot);
    TEXT_LINE(&g.objects[slot]) = scene_after_cycle_step(scene, cycle, CYCLE_STEP(o), 1);
    g.objects[slot].start_arg = CYCLE_PHASE(o);
    g.objects[slot].kind = CYCLE_SPAWN_KIND;
    object_set_px_y(&g.objects[slot], (uint16_t)(CYCLE_SPAWN_Y_HIGH << 8 | CYCLE_SPAWN_Y_LOW));     /* a cleared object: the whole pixel */
    CYCLE_STEP(o)++;
    wait = scene_after_cycle_step(scene, cycle, CYCLE_STEP(o), 0);
    if (wait == 0) {
        object_clear(object);
        return;
    }
    CYCLE_WAIT(o) = (uint8_t)wait;
}

/*
 * @routine 267B:3B9 Scene58Swing
 * @routine 2703:2D4 Scene5ASwing
 * WHAT IT DOES: Swings object $10 along X: in states 0 to 4 it gives it the state's X speed and moves it, and goes on a state
 * once its X low is past the turn (below $40 in states 0, 2 and 4, $80 or more in 1 and 3); from state 5 on it moves it at the
 * sixth speed, off to the left. `speed` holds the six speeds (8.8).
 */
void after_swing(unsigned object, const int16_t speed[6])
{
    Object *o = &g.objects[object];
    Object *swung = &g.objects[SWING_OBJECT];
    bool odd = (o->state & 1) != 0;
    bool past;

    if (o->state >= SWING_STATES) {
        swung->vx = speed[SWING_STATES];
        object_apply_velocity_x(SWING_OBJECT);
        return;
    }
    swung->vx = speed[o->state];
    object_apply_velocity_x(SWING_OBJECT);
    past = object_px_x_in_screen(swung) >= (odd ? SWING_SECOND_TURN : SWING_FIRST_TURN);
    if (odd ? past : !past)
        o->state++;
}

/*
 * @routine 267B:389 Scene58LoadPatterns
 * @routine 2703:2A4 Scene5ALoadPatterns
 * WHAT IT DOES: Copies the five rows of patterns the scene's data bank holds into the pattern store, one after the other from the
 * patterns' place, then clears itself.
 */
void after_load_patterns(unsigned object)
{
    TileWord at = scene_after_pattern_destination();

    for (unsigned row = 0; row < AFTER_PATTERN_ROWS; row++) {
        const AfterPattern *pattern = scene_after_pattern_row(row);

        tile_words_put(at.tile, at.word, pattern->words, PATTERN_WORDS);
        at.word += PATTERN_WORDS;
    }
    object_clear(object);
}

/*
 * @routine 267B:468 Scene58ShowObjectsAndClear
 * (the same code is at $8383 of the $5A overlay, which the record names by this routine)
 * WHAT IT DOES: Gives objects $13, $11 and $0F sprite attribute $10, then clears itself.
 */
void after_show_objects_and_clear(unsigned object)
{
    g.objects[SHOWN_OBJECT_A].sprite_attr = SHOWN_ATTRIBUTE;
    g.objects[SHOWN_OBJECT_B].sprite_attr = SHOWN_ATTRIBUTE;
    g.objects[SHOWN_OBJECT_C].sprite_attr = SHOWN_ATTRIBUTE;
    object_clear(object);
}

/*
 * @routine 267B:5CF Scene58SpawnSparkle
 * @routine 2703:4EA Scene5ASpawnSparkle
 * WHAT IT DOES: Starts a sparkle in one of sixteen slots picked at random, when it is free: X low at random, Y $FF00 plus 0 to
 * $7F at random, the frame `base` plus 1 to 15 at random, sprite set 3, kind 8. Returns whether one started.
 */
static bool spawn_sparkle(unsigned scene, unsigned base)
{
    unsigned slot = scene_after_sparkle_slot(scene, next_random(&g.random) & SPARKLE_SLOTS_MASK);
    unsigned frame;
    Object *s = &g.objects[slot];

    if (s->kind != 0)
        return false;
    s->x = (uint32_t)next_random(&g.random) << 8;    /* a free sparkle slot (kind 0) has screen and fraction 0: a slot is as game_reset or object_clear left it (sparkles are cleared when
                                                     they end), or is object $0F, which the scripts of scenes $58 and $5A place with kind 0 at X $0083 (command 4, no speed) */
    object_set_px_y(s, (uint16_t)(SPARKLE_Y_HIGH << 8 | (next_random(&g.random) & SPARKLE_Y_MASK)));
    frame = next_random(&g.random) & SPARKLE_FRAME_MASK;
    if (frame == 0)
        frame++;
    s->frame = (uint8_t)(frame + base);
    s->sprite_set = SPARKLE_SPRITE_SET;
    s->kind = SPARKLE_KIND_FALL;
    return true;
}

/*
 * @routine 267B:5B3 Scene58Sparkles
 * @routine 2703:4CE Scene5ASparkles
 * WHAT IT DOES: Every eight frames starts a sparkle; when the slot it picked is taken it tries again the next frame.
 */
void after_sparkles(unsigned scene, unsigned base, unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->state++;
        SCENE_TIMER(o) = SPARKLE_WAIT;
        return;
    }
    if (--SCENE_TIMER(o) != 0)
        return;
    if (spawn_sparkle(scene, base))
        SCENE_TIMER(o) = SPARKLE_WAIT;
    else
        SCENE_TIMER(o)++;
}

/*
 * @routine 267B:61F Scene58SparkleFall
 * @routine 2703:53A Scene5ASparkleFall
 * WHAT IT DOES: The sparkle's handler: falls, $40 more Y speed a frame, and is cleared once its Y high is 1 or more.
 */
void after_sparkle_fall(unsigned object)
{
    Object *o = &g.objects[object];

    o->vy = (int16_t)(o->vy + SPARKLE_GRAVITY);
    object_apply_velocity_y(object);
    if (object_y_screen(o) != 0 && (object_y_screen(o) & 0x80) == 0)
        object_clear(object);
}

/*
 * @routine 267B:574 Scene58ScrollLayers
 * @routine 2703:48F Scene5AScrollLayers
 * WHAT IT DOES: Sets the raster effect `raster`, then every frame scrolls layers 1 up to the one before `end` along X by their
 * 24-bit speeds.
 */
void after_scroll_layers(unsigned scene, unsigned raster, unsigned end, unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        g.raster_effect = (uint8_t)raster;
        o->state++;
        return;
    }
    for (unsigned layer = LAYER_FIRST; layer < end; layer++) {
        g.scroll_x[layer] = (g.scroll_x[layer] + scene_after_layer_speed(scene, layer)) & OBJ_POS_MASK;
    }
}
