/*
 * scene_58.c: the cutscene of scenes $58 and $59 (the screen after a stage, the staff text over the scrolling layers): the
 * script engine (cutscene.c, with the end that waits for RUN) with this overlay's begin, its two more commands and its kinds.
 * The handlers it shares with the $5A overlay are in scene_after_stage.c and scene_after_text.c.
 *
 * What it expects of the mode handlers (system/mode.c): the sub-mode 0 begin, the frame in sub-mode 1, and, once the end
 * command has set sub-mode 2, a RUN press that makes g.mode_done go on (cutscene_step does that, CutsceneScene.wait_for_run).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/scene_after_tables.h"
#include "menu/cutscene.h"
#include "menu/scene_after.h"
#include "object/object.h"
#include "system/reset.h"
#include "system/state.h"

enum {
    COMMAND_PLACE_TITLE_A = 9,
    COMMAND_PLACE_WORKED = 17,
    COMMAND_BRANCH_ON_PROGRESS = 18,
    OPERAND = 3,                        /* the first operand's place in a command */
    PLACE_X_LO = 4,                     /* an object's place follows its number: X low and high, Y low and high */
    PLACE_X_HI = 5,
    PLACE_Y_LO = 6,
    PLACE_Y_HI = 7,
    AFTER_PLACE = 8,
    KIND_WORKED = 4,
    TITLE_OBJECT_A = 0x2E,
    TITLE_Y_LOW = 0x40,
    PROGRESS_BITS = 0x0F,
    CYCLE_LISTS_DELAY = 9,              /* the list cycle's lists are $0C to $0E, one every nine frames */
    CYCLE_LISTS_LIMIT = 0x0F,
    LAYERS_RASTER_EFFECT = 0x1E,        /* the scrolling layers are 1 to 4 */
    LAYERS_END = 5,
    SPARKLE_BASE = 0x27
};

/* Object $10's six X speeds as low and high bytes: left, right, left, right, left, then away to the left. */
static const uint8_t SWING_LOW[6] = { 0xF0, 0x10, 0xF0, 0x10, 0xF0, 0xA0 };
static const uint8_t SWING_HIGH[6] = { 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0xFF };

/*
 * @routine 267B:014 Scene58Begin
 * WHAT IT DOES: Sub-mode 0: starts the scene: the game state wiped, the script, its frame counter $FFFF, the sub-mode on.
 * WAITS: yes, through the game's reset (the vertical blank).
 */
static WaitRun begin(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    cutscene_start(scene_after_script(AFTER_58));
    return WAIT_DONE;
}

/*
 * @routine 267B:168 Scene58CommandPlaceWorked
 * WHAT IT DOES: Command 17: an object placed at the script's X and Y, its AFTER_LIST, sprite set, start argument and SCENE_TIMER from
 * the script, kind 4 (the slide that then plays a frame list).
 */
static void place_worked(const uint8_t *script)
{
    unsigned object = script[OPERAND];
    Object *o;

    object_clear(object);
    o = &g.objects[object];
    object_set_px_x(o, (uint16_t)(script[PLACE_X_LO] | script[PLACE_X_HI] << 8));   /* a cleared object: the fractions are zero */
    object_set_px_y(o, (uint16_t)(script[PLACE_Y_LO] | script[PLACE_Y_HI] << 8));
    AFTER_LIST(o) = script[AFTER_PLACE];
    o->sprite_set = script[AFTER_PLACE + 1];
    o->start_arg = script[AFTER_PLACE + 2];
    SCENE_TIMER(o) = script[AFTER_PLACE + 3];
    o->kind = KIND_WORKED;
}

/*
 * @routine 267B:205 Scene58CommandBranchOnProgress
 * WHAT IT DOES: Command 18: when the progress byte's low four bits are all set, the script goes on at the alternative
 * ending's start and the raster stage is cleared; otherwise it goes on past the command.
 */
static void branch_on_progress(void)
{
    if ((g.progress_character & PROGRESS_BITS) != PROGRESS_BITS)
        return;
    cutscene_jump(scene_after_branch_script());
    g.raster_stage = 0;
}

/*
 * @routine 267B:1B4 Scene58CommandPlaceTitleObjectALow
 * WHAT IT DOES: Command 9 in this overlay: slot $2E emptied and started (kind 1) with the four operands as start argument and
 * the glyph object's string and waits, Y low $40 and the screen byte of X stepped down one. (No script of the overlay uses it.)
 */
static void place_title_object_low(const uint8_t *script)
{
    Object *o;

    object_clear(TITLE_OBJECT_A);
    o = &g.objects[TITLE_OBJECT_A];
    o->kind++;
    o->start_arg = script[3];
    GLYPH_STRING(o) = script[4];
    GLYPH_WAIT_LOW(o) = script[5];
    GLYPH_WAIT_HIGH(o) = script[6];
    object_set_y_low(o, TITLE_Y_LOW);
    object_set_px_x(o, (uint16_t)(object_px_x(o) - 0x100));
}

/*
 * (the engine's hook for this overlay's commands: the tags of the commands are on their functions above)
 * WHAT IT DOES: Runs commands 17 and 18, and command 9's version of this overlay. Returns whether it ran the command.
 */
static bool command(unsigned number, const uint8_t *script)
{
    switch (number) {
    case COMMAND_PLACE_TITLE_A:
        place_title_object_low(script);
        return true;
    case COMMAND_PLACE_WORKED:
        place_worked(script);
        return true;
    case COMMAND_BRANCH_ON_PROGRESS:
        branch_on_progress();
        return true;
    default:
        return false;
    }
}

static void text(unsigned object)
{
    after_text_object(AFTER_58, object);
}

static void play_list_once(unsigned object)
{
    after_play_list_once(AFTER_58, object);
}

static void slide(unsigned object)
{
    after_slide(AFTER_58, object);
}

static void slide_then_list(unsigned object)
{
    after_slide_then_list(AFTER_58, object);
}

static void shake(unsigned object)
{
    after_shake(AFTER_58, object);
}

static void cycle_lists(unsigned object)
{
    after_cycle_lists(object, CYCLE_LISTS_DELAY, CYCLE_LISTS_LIMIT);
}

static void sparkles(unsigned object)
{
    after_sparkles(AFTER_58, SPARKLE_BASE, object);
}

static void scroll_layers(unsigned object)
{
    after_scroll_layers(AFTER_58, LAYERS_RASTER_EFFECT, LAYERS_END, object);
}

static void spawn_cycle_second(unsigned object)
{
    after_spawn_cycle(AFTER_58, AFTER_CYCLE_SECOND, object);
}

static void spawn_cycle_first(unsigned object)
{
    after_spawn_cycle(AFTER_58, AFTER_CYCLE_FIRST, object);
}

static void swing(unsigned object)
{
    after_swing(object, SWING_LOW, SWING_HIGH);
}

/* The kinds, by number: 1 text, 2 play a list once, 3 slide, 4 slide then list, 5 shake, 6 cycle the lists, 7 sparkles, 8 a
   sparkle falling, 9 scroll the layers, 10 and 14 the two spawn cycles, 11 show objects and clear, 12 swing, 13 load patterns. */
static const CutsceneKind KINDS[] = {
    0, text, play_list_once, slide, slide_then_list, shake, cycle_lists, sparkles, after_sparkle_fall, scroll_layers,
    spawn_cycle_second, after_show_objects_and_clear, swing, after_load_patterns, spawn_cycle_first
};

static const CutsceneScene SCENE = { AFTER_58, KINDS, sizeof KINDS / sizeof KINDS[0], begin, true, command };

/*
 * @routine 267B:000 Scene58Step
 * WHAT IT DOES: One call of the scene (the overlay's entry 0): the handler of the sub-mode (0 begins, 1 runs a frame, 2 waits
 * for RUN).
 * WAITS: yes, through the begin.
 */
WaitRun scene_58_step(void)
{
    return cutscene_step(&SCENE);
}
