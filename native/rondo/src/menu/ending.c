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
#include "system/dev_record.h"
#include "system/dev_state.h"
#include "system/fault.h"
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
    TITLE_OBJECT_A = 0x2E,
    TITLE_OBJECT_B = 0x2F,
    TITLE_Y_A = 0xC8,
    TITLE_Y_B = 0xD8,
    KIND_WAIT_FOR_LIST = 2,             /* the kinds the place commands give */
    KIND_FLY_OFF = 3,
    SCRIPT_KIND_1 = 1,
    SCRIPT_KIND_2 = 2,
    SCRIPT_KIND_3 = 3,
    LIST_CHANNEL_KIND_2 = LIST_KIND_ONCE,
};

static uint16_t script_at;              /* the script's next command: its place in the script (ending_data.h) */
STATE_KEEP(script_at);
static bool clearing;                   /* the start-list-and-clear command's wait is running */
STATE_KEEP(clearing);
static bool frame_running;              /* this frame's counting is done: a command's wait is running */
STATE_KEEP(frame_running);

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
    script_at = 0;
    g.scene_counter = 0xFFFFu;
    g.game_sub_mode++;
    return WAIT_DONE;
}

/*
 * @routine 010D:029 EndingFrameTick
 * WHAT IT DOES: Counts one frame on the scene's 16-bit frame counter.
 */
static void frame_tick(void)
{
    g.scene_counter++;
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
static unsigned place_object(const CutsceneStep *c)
{
    unsigned object = c->place.object;

    object_clear(object);
    object_set_px_x(&g.objects[object], c->place.x);   /* a cleared object: the fractions are zero */
    object_set_px_y(&g.objects[object], c->place.y);
    return object;
}

/*
 * @routine 010D:157 EndingCommandPlaceTitleObjectA
 * @routine 010D:17E EndingCommandPlaceTitleObjectB
 * WHAT IT DOES: Empties the object, gives it kind 1 and the command's four operands, and its Y place $C8 (the first, object
 * $2E) or $D8 (the second, object $2F). The ending's script (gen/ending_data.c) holds the commands 0, 1, 2, 3, 4, 6, 8, 13, 14 and 15 only, so
 * these two and command 11 are entries of the original's table (010D:806A) that its script does not use.
 */
static void place_title_object(const CutsceneStep *c, unsigned object, uint8_t y)
{
    object_clear(object);
    g.objects[object].kind++;
    g.objects[object].start_arg = c->title.start_arg;
    GLYPH_STRING(&g.objects[object]) = c->title.string;
    GLYPH_WAIT(&g.objects[object]) = c->title.wait;
    object_set_px_y_in_screen(&g.objects[object], y);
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
 *   15 reads the ADPCM memory into the four pairs of RAM banks from bank base+$10 (EndingCommandLoadBanks 010D:1A5)
 * Returns WAIT_ON while the command waits (the blanking of the screen), and false in `advance` for the end command.
 * WAITS: yes, in command 0 (the screen's blanking waits a frame).
 * The blanking is the game's (screen_clear); the original's block move after the objects are emptied (reference
 * EndingCommandStartList: block_move_tai of $EE bytes to ScrollXFrac $3E00) fills the block ClearScreenState has just cleared
 * (include/ram.h: ScrollStateClearEnd $3EEE is "the first byte past what ClearScreenState clears from ScrollXFrac", and
 * $3E00 + $EE is $3EEE); StartListChannel0Kind2 before it and EndingClearObjects after it do not write the scroll block.
 * Command 15 filled RAM banks from the loaded sound for the VRAM lists; those lists are generated with its bytes, so it does nothing.
 */
static WaitRun run_command(const CutsceneStep *c, bool *advance)
{
    unsigned command = c->command;
    unsigned object;

    *advance = true;
    switch (command) {
    case COMMAND_START_LIST_AND_CLEAR:
        if (!clearing) {
            list_channel_start(0, LIST_CHANNEL_KIND_2, c->operand);
            clearing = true;
        }
        if (screen_clear() == WAIT_ON)
            return WAIT_ON;
        clearing = false;
        clear_objects();
        break;
    case COMMAND_START_LIST:
        list_channel_start(0, LIST_CHANNEL_KIND_2, c->operand);
        break;
    case COMMAND_START_SCRIPT_1:
        script_slot_start(0, SCRIPT_KIND_1, c->operand);
        break;
    case COMMAND_START_SCRIPT_2:
        script_slot_start(0, SCRIPT_KIND_2, c->operand);
        break;
    case COMMAND_START_SCRIPT_3:
        script_slot_start(0, SCRIPT_KIND_3, c->operand);
        break;
    case COMMAND_END:
        g.mode_done--;
        *advance = false;
        break;
    case COMMAND_PLACE_KIND:
        object = place_object(c);
        g.objects[object].kind = c->place.after[0];
        break;
    case COMMAND_PLACE_FRAME:
        object = place_object(c);
        g.objects[object].frame = c->place.after[0];
        g.objects[object].sprite_set = c->place.after[1];
        break;
    case COMMAND_PLACE_NEXT:
        object = place_object(c);
        g.objects[object].start_arg = c->place.after[0];
        LIST_HOLDS(&g.objects[object]) = c->place.list_holds;
        g.objects[object].sprite_set = c->place.after[1];
        g.objects[object].kind = KIND_WAIT_FOR_LIST;
        dev_record_list_object((unsigned)object, c->place.list_holds, KIND_WAIT_FOR_LIST);
        break;
    case COMMAND_PLACE_TIMED:
        object = place_object(c);
        g.objects[object].frame = c->place.after[0];
        g.objects[object].sprite_set = c->place.after[1];
        g.objects[object].start_arg = c->place.after[2];
        SCENE_TIMER(&g.objects[object]) = c->place.after[3];
        g.objects[object].kind = KIND_FLY_OFF;
        break;
    case COMMAND_SKIP:
        break;
    case COMMAND_CD_PLAY:
        music_track(c->operand, false);
        break;
    case COMMAND_PLACE_TITLE_A:
        place_title_object(c, TITLE_OBJECT_A, TITLE_Y_A);
        break;
    case COMMAND_PLACE_TITLE_B:
        place_title_object(c, TITLE_OBJECT_B, TITLE_Y_B);
        break;
    case COMMAND_SUB_MODE_TWO:
        g.game_sub_mode = 2;
        break;
    case COMMAND_LOAD_BANKS:            /* command 15 read the loaded sound into RAM banks $10 up, for its VRAM lists to read:
                                           those lists are generated with those bytes (tools/tablegen), so nothing is left to do */
        break;
    default:
        /* The command table at 010D:806A: 16 words (0x8090 0x80AB 0x8067 0x80CD 0x80F6 0x80C2 0x80B2 0x80BA 0x80C5 0x8157 0x817E
           0x808A 0x80A4 0x80DC 0x810B 0x81A5), then 0x02A9 0x3185, which are code bytes. */
        fault("EndingScriptStep", "command", command, 16);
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
        const CutsceneStep *c = ending_script() + script_at;
        bool advance;

        if (c->time != g.scene_counter)
            return WAIT_DONE;
        if (run_command(c, &advance) == WAIT_ON)
            return WAIT_ON;
        if (!advance)
            return WAIT_DONE;
        script_at++;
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

/* The tables the palette effects and the list channels read in the ending's bank: kinds 1 and 2 of the effects, the
   video-memory lists and the list of copies (kind 3, ending_objects.c start_list_3), which the ending's scripts and objects
   use; the others it does not start. */
static const OverlayTables ending_tables = {
    .effect_list = ending_effect_list,
    .effect_fade_list = ending_effect_fade_list,
    .copy_list = ending_copy_list,
    .vram_list = ending_vram_list
};

/*
 * @routine 0111:003 EndingEffectEntry (the palette effects' step of the ending's bank)
 * @routine 0111:548 EffectVceSave0111
 * @routine 0111:552 EffectVceRestore0111
 * @routine 0111:2AE EndingEffectStep
 * @routine 0111:2DA EndingEffectDispatch
 * @routine 0111:2F8 EndingEffectList
 * @routine 0111:371 EndingEffectFade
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
STATE_TARGET(ending);

const Overlay *ending_overlay(uint8_t scene)
{
    return scene == ENDING_SCENE ? &ending : 0;
}
