/*
 * cutscene.c: the script engine of the cutscene overlays (menu/cutscene.h; the record's menu/scene_engine.c).
 *
 * A script is a run of commands: the command number, the frame count (two bytes) at which it is due, and its operands. Each
 * frame the engine counts the frame, runs the commands that are due (a command steps the script past itself and the next is
 * tried at once), and then steps every object that has a kind.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/cutscene_tables.h"
#include "data/data.h"
#include "menu/cutscene.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/state.h"
#include "video/video.h"

/*
 * @routine 25D3:1C0 Scene5CCommandLoadBanks (and 224B:1C8, 20BC:1D6, 1E61:1D2, 267B:21B, 2703:1D6 in the other cutscene overlays,
 * and the ending's 010D:1A5 EndingCommandLoadBanks)
 * WHAT IT DOES: Command 15: for blocks 0 to 3, the 16 KB of ADPCM memory from block times $4000 read into the two RAM banks the
 * original mapped at MPR5 and MPR6 for it (from $10 past the game's first bank).
 * WAITS: no (the original's ad_read waited for the ADPCM to be idle; the native unit keeps no memory to wait on).
 */
void menu_load_banks_from_adpcm(void)
{
    static uint8_t block_bytes[ADPCM_BANK_BLOCK_BYTES];

    for (unsigned block = 0; block < ADPCM_BANK_BLOCKS; block++) {
        (void)adpcm_memory_read(block * ADPCM_BANK_BLOCK_BYTES, block_bytes, ADPCM_BANK_BLOCK_BYTES);
        scene_banks_from_adpcm(block, block_bytes);
    }
}

enum {
    SUB_MODE_BEGIN = 0,
    SUB_MODE_FRAME = 1,
    SUB_MODE_WAIT_FOR_RUN = 2,
    SCENE_OBJECTS = 0x58,
    COMMAND_START_LIST_AND_CLEAR = 0,
    COMMAND_START_SCRIPT_1 = 1,
    COMMAND_END = 2,
    COMMAND_PLACE_KIND = 3,
    COMMAND_PLACE_FRAME = 4,
    COMMAND_PLAY_ADPCM = 5,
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
    COMMAND_SET_SCROLL = 16,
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
    KIND_PLAY_LIST = 2,
    KIND_SLIDE = 3,
    SCRIPT_KIND_1 = 1,
    SCRIPT_KIND_2 = 2,
    SCRIPT_KIND_3 = 3,
    COUNTER_START = 0xFF,
    TIMER_LOW = 2,                      /* g.wait_timer[2] and [3]: the scene's frame counter, two bytes */
    TIMER_HIGH = 3
};

static const uint8_t *script;           /* the script's next command */
static bool clearing;                   /* the start-list-and-clear command's wait is running */
static bool frame_running;              /* this frame's counting is done: a command's wait is running */

/*
 * @routine 25D3:000 Scene5CStep
 * WHAT IT DOES: One call of the scene: the handler of the sub-mode (0 begins, 1 runs a frame).
 */
static WaitRun frame(const CutsceneScene *s);

WaitRun cutscene_step(const CutsceneScene *scene)
{
    switch (g.game_sub_mode) {
    case SUB_MODE_BEGIN:
        return scene->begin();
    case SUB_MODE_FRAME:
        return frame(scene);
    case SUB_MODE_WAIT_FOR_RUN:
        /* @routine 267B:032 Scene58WaitForRun: after the script ends, the mode is done when RUN is newly pressed. */
        if (scene->wait_for_run && (pad_pressed(0) & PAD_RUN) != 0)
            g.mode_done++;
        return WAIT_DONE;
    default:
        return WAIT_DONE;
    }
}

/*
 * @routine 25D3:00B Scene5CBegin (the end of each overlay's begin)
 * WHAT IT DOES: The scene's script set, its frame counter $FFFF, and on to the next sub-mode.
 */
void cutscene_start(const uint8_t *start)
{
    script = start;
    g.wait_timer[TIMER_LOW] = COUNTER_START;
    g.wait_timer[TIMER_HIGH] = COUNTER_START;
    g.game_sub_mode++;
}

void cutscene_jump(const uint8_t *to)
{
    script = to;
}

/*
 * @routine 25D3:029 Scene5CFrameTick
 * WHAT IT DOES: One frame counted on the scene's 16-bit counter (the bytes of EndingFrameTick).
 */
static void frame_tick(void)
{
    if (++g.wait_timer[TIMER_LOW] == 0)
        g.wait_timer[TIMER_HIGH]++;
}

/*
 * @routine 25D3:14C Scene5CClearObjects
 * @routine 1E61:15E Scene0EClearObjects
 * @routine 20BC:162 Scene0CClearObjects
 * @routine 224B:154 Scene02ClearObjects
 * @routine 267B:18E Scene58ClearObjects
 * WHAT IT DOES: Empties every object.
 */
static void clear_objects(void)
{
    for (unsigned slot = 0; slot < SCENE_OBJECTS; slot++)
        object_clear(slot);
}

/*
 * @routine 25D3:156 Scene5CPlaceObject
 * @routine 1E61:168 Scene0EPlaceObject
 * @routine 20BC:16C Scene0CPlaceObject
 * @routine 224B:15E Scene02PlaceObject
 * @routine 267B:198 Scene58PlaceObject
 * WHAT IT DOES: Empties the object the command names and gives it the place the command holds.
 * Returns the object.
 */
static unsigned place_object(void)
{
    unsigned object = script[OPERAND];

    object_clear(object);
    object_set_px_x(&g.objects[object], (uint16_t)(script[PLACE_X_LO] | script[PLACE_X_HI] << 8));   /* a cleared object: the fractions are zero */
    object_set_px_y(&g.objects[object], (uint16_t)(script[PLACE_Y_LO] | script[PLACE_Y_HI] << 8));
    return object;
}

/* A title object (kind 1) placed from the command: its start argument and three fields, and its Y. */
static void place_title_object(unsigned object, uint8_t y)
{
    object_clear(object);
    g.objects[object].kind++;
    g.objects[object].start_arg = script[3];
    GLYPH_STRING(&g.objects[object]) = script[4];
    GLYPH_WAIT_LOW(&g.objects[object]) = script[5];
    GLYPH_WAIT_HIGH(&g.objects[object]) = script[6];
    object_set_y_low(&g.objects[object], y);
}

/*
 * @routine 25D3:0A5 Scene5CCommandStartListAndClear and the others
 * @routine 25D3:0B9 Scene5CCommandStartList (and the copies: 1E61:0CB Scene0ECommandStartList, 20BC:0CF Scene0CCommandStartList,
 *   224B:0C1 Scene02CommandStartList)
 * WHAT IT DOES: Runs the command the script is at. Returns WAIT_ON while the command waits (the clear of the screen), and
 * false in `advance` for the end command, which does not step the script past itself.
 */
static WaitRun run_command(const CutsceneScene *s, unsigned command, bool *advance)
{
    unsigned object;

    *advance = true;
    if (s->command != 0 && s->command(command, script))
        return WAIT_DONE;
    switch (command) {
    case COMMAND_START_LIST_AND_CLEAR:
        if (!clearing) {
            list_channel_start(0, 2, script[OPERAND]);
            clearing = true;
        }
        if (screen_clear() == WAIT_ON)
            return WAIT_ON;
        clearing = false;
        clear_objects();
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
        if (s->wait_for_run)
            g.game_sub_mode = SUB_MODE_WAIT_FOR_RUN;
        else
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
    case COMMAND_PLAY_ADPCM:
        voice_play(script[OPERAND]);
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
    case COMMAND_START_LIST:
        list_channel_start(0, 2, script[OPERAND]);
        break;
    case COMMAND_PLACE_NEXT:
        object = place_object();
        g.objects[object].start_arg = script[AFTER_PLACE];
        g.objects[object].sprite_set = script[AFTER_PLACE + 1];
        g.objects[object].kind = KIND_PLAY_LIST;
        break;
    case COMMAND_PLACE_TIMED:
        object = place_object();
        g.objects[object].frame = script[AFTER_PLACE];
        g.objects[object].sprite_set = script[AFTER_PLACE + 1];
        g.objects[object].start_arg = script[AFTER_PLACE + 2];
        SCENE_TIMER(&g.objects[object]) = script[AFTER_PLACE + 3];
        g.objects[object].kind = KIND_SLIDE;
        break;
    case COMMAND_LOAD_BANKS:
        menu_load_banks_from_adpcm();
        break;
    case COMMAND_SET_SCROLL:
        g.scroll_x[0] = scroll_with_high(g.scroll_x[0], (uint8_t)(script[OPERAND] >> 4));
        g.scroll_y[0] = scroll_with_high(g.scroll_y[0], (uint8_t)(script[OPERAND] & 0x0F));
        break;
    default:
        break;
    }
    return WAIT_DONE;
}

/*
 * @routine 25D3:050 Scene5CScriptStep
 * @routine 25D3:041 Scene5CScriptAdvance
 * WHAT IT DOES: Runs the script's command when its two time bytes equal the frame counter, steps the script past it by the
 * command's length and tries the next at once.
 */
static WaitRun script_step(const CutsceneScene *s)
{
    for (;;) {
        unsigned command = script[0];
        bool advance;

        if (script[1] != g.wait_timer[TIMER_LOW] || script[2] != g.wait_timer[TIMER_HIGH])
            return WAIT_DONE;
        if (run_command(s, command, &advance) == WAIT_ON)
            return WAIT_ON;
        if (!advance)
            return WAIT_DONE;
        /* The length is that of the command the script is at now: a branch has moved it. */
        script += cutscene_command_length(s->scene, script[0]);
    }
}

/*
 * @routine 25D3:1F5 Scene5CObjectsStep
 * @routine 25D3:204 Scene5CDispatchKind
 * WHAT IT DOES: Steps every object that has a kind by the handler its scene gives the kind.
 */
static void objects_step(const CutsceneScene *s)
{
    for (unsigned slot = 0; slot < SCENE_OBJECTS; slot++) {
        unsigned kind = g.objects[slot].kind;

        if (kind != 0 && kind < s->kind_count && s->kinds[kind] != 0)
            s->kinds[kind](slot);
    }
}

/*
 * @routine 25D3:01F Scene5CFrame
 * WHAT IT DOES: One frame of the scene: the frame counted, the script's command run if due, every object run.
 * WAITS: yes, in the command that clears the screen.
 */
static WaitRun frame(const CutsceneScene *s)
{
    if (!frame_running) {
        frame_tick();
        frame_running = true;
    }
    if (script_step(s) == WAIT_ON)
        return WAIT_ON;
    frame_running = false;
    objects_step(s);
    return WAIT_DONE;
}

/*
 * @routine 25D3:293 Scene5CPlayListOnce
 * WHAT IT DOES: Plays the start argument's frame list once; when the list ends the object goes on a state, unless the
 * argument is negative.
 */
void cutscene_play_list_once(unsigned scene, unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state != 0)
        return;
    if (object_step_frames(object, cutscene_frame_list(scene, o->start_arg)) != FRAME_LIST_ENDED)
        return;
    if ((o->start_arg & 0x80) == 0)
        o->state++;
}

/*
 * @routine 25D3:2A9 Scene5CSlideForCount
 * WHAT IT DOES: Gives the object the speeds its start argument names, then moves it for SCENE_TIMER frames.
 */
void cutscene_slide_for_count(unsigned scene, unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->vx = (int16_t)(cutscene_slide_speed(scene, 0, o->start_arg) | cutscene_slide_speed(scene, 1, o->start_arg) << 8);
        o->vy = (int16_t)(cutscene_slide_speed(scene, 2, o->start_arg) | cutscene_slide_speed(scene, 3, o->start_arg) << 8);
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    object_apply_velocity(object);
    if (--SCENE_TIMER(o) == 0)
        o->state++;
}
