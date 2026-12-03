/*
 * ending.c: the ending's script engine (the record's menu/ending.c, sectors $010D and $010E of scene 7's overlay) and the
 * overlay it gives the scene.
 *
 * It is the cutscene engine's twin (cutscene.c): a script is a run of commands (the command number, the frame count it is due
 * at in two bytes, its operands); each frame the engine counts the frame, runs the commands that are due (a command steps the
 * script past itself and the next is tried at once) and then steps every object that has a kind. It differs from the cutscene
 * engine in four ways, which is why it has its own file: its table of command lengths is its own overlay's, the fifth command
 * does nothing (the cutscene engine plays a voice), there is no sixteenth command (the scroll's set), and the sub-mode that
 * waits for RUN does not exist (its table has two entries).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/ending_tables.h"
#include "menu/ending.h"
#include "menu/overlay_tables.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/reset.h"
#include "system/state.h"

enum {
    SUB_MODE_BEGIN = 0,
    SUB_MODE_FRAME = 1,
    COMMAND_START_LIST_AND_CLEAR = 0,
    COMMAND_START_SCRIPT_1 = 1,
    COMMAND_END = 2,
    COMMAND_PLACE_KIND = 3,
    COMMAND_PLACE_FRAME = 4,
    COMMAND_SKIP = 5,
    COMMAND_START_SCRIPT_2 = 6,
    COMMAND_START_SCRIPT_3 = 7,
    COMMAND_CD_PLAY = 8,
    COMMAND_PLACE_TITLE_A = 9,
    COMMAND_PLACE_TITLE_B = 10,
    COMMAND_SUB_MODE_TWO = 11,
    COMMAND_START_LIST = 12,
    COMMAND_PLACE_NEXT = 13,
    COMMAND_PLACE_TIMED = 14,
    COMMAND_LOAD_BANKS = 15,
    OPERAND = 3,                        /* the first operand's place in a command */
    PLACE_X_LO = 4,                     /* an object's place follows its number: X low and high, Y low and high */
    PLACE_X_HI = 5,
    PLACE_Y_LO = 6,
    PLACE_Y_HI = 7,
    AFTER_PLACE = 8,
    TITLE_OBJECT_A = 0x2E,
    TITLE_OBJECT_B = 0x2F,
    TITLE_Y_A = 0xC8,
    TITLE_Y_B = 0xD8,
    KIND_WAIT_FOR_LIST = 2,             /* the kinds the place commands give */
    KIND_FLY_OFF = 3,
    SCRIPT_KIND_1 = 1,
    SCRIPT_KIND_2 = 2,
    SCRIPT_KIND_3 = 3,
    LIST_CHANNEL_KIND_2 = 2,
    COUNTER_START = 0xFF,
    TIMER_LOW = 2,                      /* g.wait_timer[2] and [3]: the scene's frame counter, two bytes */
    TIMER_HIGH = 3
};

static const uint8_t *script;           /* the script's next command */
static bool clearing;                   /* the start-list-and-clear command's wait is running */
static bool frame_running;              /* this frame's counting is done: a command's wait is running */

/*
 * @routine 010D:00B EndingBegin
 * WHAT IT DOES: Starts the ending: the game state wiped, the script set to its start, its frame counter $FFFF, and the
 * sub-mode goes on.
 * WAITS: yes, through the game's reset (the vertical blank).
 */
static WaitRun begin(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    script = ending_script();
    g.wait_timer[TIMER_LOW] = COUNTER_START;
    g.wait_timer[TIMER_HIGH] = COUNTER_START;
    g.game_sub_mode++;
    return WAIT_DONE;
}

/*
 * @routine 010D:029 EndingFrameTick
 * WHAT IT DOES: Counts one frame on the scene's 16-bit frame counter.
 */
static void frame_tick(void)
{
    if (++g.wait_timer[TIMER_LOW] == 0)
        g.wait_timer[TIMER_HIGH]++;
}

/*
 * @routine 010D:131 EndingClearObjects
 * WHAT IT DOES: Empties every object.
 */
static void clear_objects(void)
{
    for (unsigned slot = 0; slot < OBJECT_END; slot++)
        object_clear(slot);
}

/*
 * @routine 010D:13B EndingPlaceObject
 * WHAT IT DOES: Empties the object the command names and gives it the place the command holds (the overlay's copy of
 * ScriptPlaceObject). Returns the object.
 */
static unsigned place_object(void)
{
    unsigned object = script[OPERAND];

    object_clear(object);
    object_set_px_x(&g.objects[object], (uint16_t)(script[PLACE_X_LO] | script[PLACE_X_HI] << 8));   /* a cleared object: the fractions are zero */
    object_set_px_y(&g.objects[object], (uint16_t)(script[PLACE_Y_LO] | script[PLACE_Y_HI] << 8));
    return object;
}

/*
 * @routine 010D:157 EndingCommandPlaceTitleObjectA
 * @routine 010D:17E EndingCommandPlaceTitleObjectB
 * WHAT IT DOES: Empties the object, gives it kind 1 and the command's four operands, and its Y place $C8 (the first, object
 * $2E) or $D8 (the second, object $2F). The ending's script has neither command, and kind 1 has no code in this overlay (its
 * table entry is zero), so nothing ever runs these.
 */
static void place_title_object(unsigned object, uint8_t y)
{
    object_clear(object);
    g.objects[object].kind++;
    g.objects[object].start_arg = script[OPERAND];
    GLYPH_STRING(&g.objects[object]) = script[OPERAND + 1];
    GLYPH_WAIT_LOW(&g.objects[object]) = script[OPERAND + 2];
    GLYPH_WAIT_HIGH(&g.objects[object]) = script[OPERAND + 3];
    object_set_y_low(&g.objects[object], y);
}

/*
 * @routine 010D:090 EndingCommandStartList
 * @routine 010D:0A4 EndingCommandStartListOnly
 * @routine 010D:0AB EndingCommandStartScript1
 * @routine 010D:0B2 EndingCommandStartScript2
 * @routine 010D:0BA EndingCommandStartScript3
 * @routine 010D:0C5 EndingCommandCdPlay
 * @routine 010D:0CD EndingCommandPlaceKind
 * @routine 010D:0DC EndingCommandPlaceNext
 * @routine 010D:0F6 EndingCommandPlaceFrame
 * @routine 010D:10B EndingCommandPlaceTimed
 * @routine 010D:1A5 EndingCommandLoadBanks
 * @routine 010D:08A EndingCommandSubModeTwo
 * @routine 010D:0C2 EndingCommandSkip
 * @routine 010D:067 EndingModeDoneBack
 * WHAT IT DOES: Runs the command the script is at.
 *   0  starts list channel 0 as kind 2 with the operand's list, blanks the screen and empties every object
 *   1  starts script slot 0 as kind 1 (the palette effect that is a list of palettes) with the operand's script
 *   2  the end: takes one off g.mode_done (the mode is done) and does not step the script on
 *   3  places an object (its number and place) and gives it the kind the byte after the place names
 *   4  places an object and gives it a frame and a sprite set
 *   5  nothing
 *   6  starts script slot 0 as kind 2 (the palettes' fade); 7 as kind 3
 *   8  plays the CD track the operand names, once
 *   9, 10  the two title objects; 11 puts the mode in sub-mode 2 (no code there); 12 starts list channel 0 alone
 *   13 places an object that plays a list: the list (its start argument) and the sprite set, kind 2
 *   14 places an object that flies off: frame, sprite set, speed number and count, kind 3
 *   15 (REMOVED) read the ADPCM memory into the four pairs of RAM banks from bank base+$10 (EndingCommandLoadBanks 010D:1A5)
 * Returns WAIT_ON while the command waits (the blanking of the screen), and false in `advance` for the end command.
 * WAITS: yes, in command 0 (the screen's blanking waits a frame).
 * The blanking is the game's (screen_clear); the original's block move that zeroes the scroll block after the objects are
 * emptied is the same block the blanking has just zeroed, and nothing between wrote it, so it is not done twice.
 * Command 15 is removed. The record's evidence: the ending's code maps no bank and reads nothing from $A000 up except in this
 * command (ending.c has no other tam and no read from that range); the banks it fills (the game's RAM banks from base+$10, the
 * stage's common block) are loaded again by the scene load that ModeEnding makes next (SCENE_COMMON), before anything reads
 * them; and the native game has no ADPCM memory to copy (its sounds are played from their files).
 */
static WaitRun run_command(unsigned command, bool *advance)
{
    unsigned object;

    *advance = true;
    switch (command) {
    case COMMAND_START_LIST_AND_CLEAR:
        if (!clearing) {
            list_channel_start(0, LIST_CHANNEL_KIND_2, script[OPERAND]);
            clearing = true;
        }
        if (screen_clear() == WAIT_ON)
            return WAIT_ON;
        clearing = false;
        clear_objects();
        break;
    case COMMAND_START_LIST:
        list_channel_start(0, LIST_CHANNEL_KIND_2, script[OPERAND]);
        break;
    case COMMAND_START_SCRIPT_1:
        script_slot_start(0, SCRIPT_KIND_1, script[OPERAND]);
        break;
    case COMMAND_START_SCRIPT_2:
        script_slot_start(0, SCRIPT_KIND_2, script[OPERAND]);
        break;
    case COMMAND_START_SCRIPT_3:
        script_slot_start(0, SCRIPT_KIND_3, script[OPERAND]);
        break;
    case COMMAND_END:
        g.mode_done--;
        *advance = false;
        break;
    case COMMAND_PLACE_KIND:
        object = place_object();
        g.objects[object].kind = script[AFTER_PLACE];
        break;
    case COMMAND_PLACE_FRAME:
        object = place_object();
        g.objects[object].frame = script[AFTER_PLACE];
        g.objects[object].sprite_set = script[AFTER_PLACE + 1];
        break;
    case COMMAND_PLACE_NEXT:
        object = place_object();
        g.objects[object].start_arg = script[AFTER_PLACE];
        g.objects[object].sprite_set = script[AFTER_PLACE + 1];
        g.objects[object].kind = KIND_WAIT_FOR_LIST;
        break;
    case COMMAND_PLACE_TIMED:
        object = place_object();
        g.objects[object].frame = script[AFTER_PLACE];
        g.objects[object].sprite_set = script[AFTER_PLACE + 1];
        g.objects[object].start_arg = script[AFTER_PLACE + 2];
        SCENE_TIMER(&g.objects[object]) = script[AFTER_PLACE + 3];
        g.objects[object].kind = KIND_FLY_OFF;
        break;
    case COMMAND_SKIP:
        break;
    case COMMAND_CD_PLAY:
        music_track(script[OPERAND], false);
        break;
    case COMMAND_PLACE_TITLE_A:
        place_title_object(TITLE_OBJECT_A, TITLE_Y_A);
        break;
    case COMMAND_PLACE_TITLE_B:
        place_title_object(TITLE_OBJECT_B, TITLE_Y_B);
        break;
    case COMMAND_SUB_MODE_TWO:
        g.game_sub_mode = 2;
        break;
    case COMMAND_LOAD_BANKS:
        break;                          /* removed: see the comment above */
    default:
        menu_unconverted("a command of the ending's script past the sixteen its table has");
        *advance = false;
        break;
    }
    return WAIT_DONE;
}

/*
 * @routine 010D:04F EndingScriptStep
 * @routine 010D:040 EndingScriptAdvance
 * WHAT IT DOES: Runs the script's command when its two time bytes equal the frame counter, steps the script past it by the
 * command's length (from the overlay's table) and tries the next at once.
 * WAITS: yes, in a command that waits.
 */
static WaitRun script_step(void)
{
    for (;;) {
        unsigned command = script[0];
        bool advance;

        if (script[1] != g.wait_timer[TIMER_LOW] || script[2] != g.wait_timer[TIMER_HIGH])
            return WAIT_DONE;
        if (run_command(command, &advance) == WAIT_ON)
            return WAIT_ON;
        if (!advance)
            return WAIT_DONE;
        script += ending_command_length(command);
    }
}

/*
 * @routine 010D:1DA EndingObjectsStep
 * WHAT IT DOES: Runs every object of the scene that has a kind (the slots from 0 up, each one's kind read as its turn
 * comes), by the code its kind names.
 */
static void objects_step(void)
{
    for (unsigned slot = 0; slot < OBJECT_END; slot++) {
        unsigned kind = g.objects[slot].kind;

        if (kind != 0)
            ending_object_step(kind, slot);
    }
}

/*
 * @routine 010D:01F EndingFrame
 * WHAT IT DOES: One frame of the ending: the frame counted, the script's next command run if it is due, and every object
 * run.
 * WAITS: yes, in the command that blanks the screen.
 */
static WaitRun frame(void)
{
    if (!frame_running) {
        frame_tick();
        frame_running = true;
    }
    if (script_step() == WAIT_ON)
        return WAIT_ON;
    frame_running = false;
    objects_step();
    return WAIT_DONE;
}

/*
 * @routine 010D:000 EndingStep
 * WHAT IT DOES: One call of the ending's mode (the overlay's entry 0): the handler of the sub-mode (0 begins the ending, 1
 * runs a frame of it). The overlay's table has no word for sub-mode 2, which the script's command 11 would set (the script
 * has none), so any other sub-mode does nothing.
 * WAITS: yes, through the begin (the game's reset).
 */
WaitRun ending_step(void)
{
    switch (g.game_sub_mode) {
    case SUB_MODE_BEGIN:
        return begin();
    case SUB_MODE_FRAME:
        return frame();
    default:
        return WAIT_DONE;
    }
}

/* The tables the palette effects and the list channels read in the ending's bank: kinds 1 and 2 of the effects and the lists
   of video-memory lists, which the ending's scripts use; the others it does not start. */
static const OverlayTables ending_tables = {
    ending_effect_list, ending_effect_fade_list, 0, 0, ending_effect_blocks, 0, 0, ending_channel_list, 0, 0, ending_vram_list
};

/*
 * @routine 0111:003 EndingEffectEntry (the palette effects' step of the ending's bank)
 * WHAT IT DOES: The palette effects' step with the ending's tables (the code is the title's, effects.c).
 */
static WaitRun ending_effects_frame(void)
{
    return effects_run(&ending_tables);
}

/*
 * @routine 0111:018 RunListChannel0111
 * @routine 0111:000 VecRunListChannels0111
 * @routine 0111:009 RunListChannels0111
 * @routine 0111:133 AddToListWord0111
 * @routine 0111:151 VramListFromIndex0111
 * @routine 0111:169 VramListRun0111
 * @routine 0111:1CD VramCommandsFetch0111
 * @routine 0111:201 VramCommandsNext0111
 * @routine 0111:20E VramCommandsRepeat0111
 * @routine 0111:22B VramCommandsPairs0111
 * @routine 0111:247 VramCommandsAddressAdd0111
 * @routine 0111:266 VramCommandsAddress0111
 * @routine 0111:27F CopyWordsToVdc0111
 * WHAT IT DOES: The list channels' run with the ending's tables: the bank's code is a copy of the title's (00C5), so it is
 * list_channels.c with another set of tables, not a second copy.
 */
static WaitRun ending_list_channels_frame(void)
{
    return list_channels_run(&ending_tables);
}

static const Overlay ending = {
    { ending_step, 0, 0, 0, 0 },
    { ending_effects_frame, ending_list_channels_frame, 0 }
};

const Overlay *ending_overlay(uint8_t scene)
{
    return scene == ENDING_SCENE ? &ending : 0;
}
