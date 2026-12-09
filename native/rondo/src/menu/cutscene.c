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
#include "data/scene_after_tables.h"
#include "menu/cutscene.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/dev_record.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/state.h"
#include "video/video.h"

enum {
    SUB_MODE_BEGIN = 0,
    SUB_MODE_FRAME = 1,
    SUB_MODE_WAIT_FOR_RUN = 2,
    SUB_MODES = 3,                      /* of the overlays that wait for RUN (the table's three entries); the others have two */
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
    TITLE_OBJECT_A = 0x2E,
    TITLE_OBJECT_B = 0x2F,
    TITLE_Y_A = 0xC8,
    TITLE_Y_B = 0xD8,
    KIND_PLAY_LIST = 2,
    KIND_SLIDE = 3,
    SCRIPT_KIND_1 = 1,
    SCRIPT_KIND_2 = 2,
    SCRIPT_KIND_3 = 3,
};

/* The script's next command, as the scene whose tables hold the script, the script's number in them (the character's, or $58's
   branch: 1) and the command's place in it. */
static uint8_t script_scene;
STATE_KEEP(script_scene);
static uint8_t script_number;
STATE_KEEP(script_number);
static uint16_t script_at;
STATE_KEEP(script_at);
static bool clearing;                   /* the start-list-and-clear command's wait is running */
STATE_KEEP(clearing);
static bool frame_running;              /* this frame's counting is done: a command's wait is running */
STATE_KEEP(frame_running);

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
        if (!scene->wait_for_run) {
            fault("SceneStep", "sub-mode", g.game_sub_mode, SUB_MODES);
            return WAIT_DONE;
        }
        if ((pad_pressed(0) & PAD_RUN) != 0)
            g.mode_done++;
        return WAIT_DONE;
    default:
        break;
    }
    /* The original's step jumps through a table of the sub-mode's handlers at $8007 (the overlays of scenes $02, $0A,
       $0C, $0E, $5C) or $800E (the overlays of the scenes after a stage, $58 and $5A). Disc words: $5C 800B 801F, $02 800B 8027,
       $0E 800B 8031, $0C 800B 8035, $0A 800B 8031, then 0620 (code bytes): two entries; $58 8014 8028 8032 and $5A 8014 8028 8032,
       then 0620: three. */
    fault("SceneStep", "sub-mode", g.game_sub_mode, SUB_MODES);
    return WAIT_DONE;
}

/*
 * @routine 25D3:00B Scene5CBegin
 * WHAT IT DOES: The scene's script set, its frame counter $FFFF, and on to the next sub-mode.
 */
void cutscene_start(unsigned scene, unsigned number)
{
    script_scene = (uint8_t)scene;
    script_number = (uint8_t)number;
    script_at = 0;
    g.scene_counter = 0xFFFFu;
    g.game_sub_mode++;
}

void cutscene_jump(unsigned number)
{
    script_number = (uint8_t)number;
    script_at = 0;
}

/* The command the script is at. */
static const CutsceneStep *current(void)
{
    const CutsceneStep *steps;

    if (script_scene == AFTER_58 || script_scene == AFTER_5A)
        steps = script_number == 0 ? scene_after_script(script_scene) : scene_after_branch_script();
    else
        steps = cutscene_script(script_scene, script_number);
    return steps + script_at;
}

/*
 * @routine 25D3:029 Scene5CFrameTick
 * WHAT IT DOES: One frame counted on the scene's 16-bit counter (the bytes of EndingFrameTick).
 */
static void frame_tick(void)
{
    g.scene_counter++;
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
static unsigned place_object(const CutsceneStep *c)
{
    unsigned object = c->place.object;

    object_clear(object);
    object_set_px_x(&g.objects[object], c->place.x);   /* x_lo and x_hi, as the original's place writes them */
    object_set_px_y(&g.objects[object], c->place.y);
    return object;
}

/* A title object (kind 1) placed from the command: its start argument and three fields, and its Y. */
static void place_title_object(const CutsceneStep *c, unsigned object, uint8_t y)
{
    object_clear(object);
    g.objects[object].kind++;
    g.objects[object].start_arg = c->title.start_arg;
    GLYPH_STRING(&g.objects[object]) = c->title.string;
    GLYPH_WAIT(&g.objects[object]) = c->title.wait;
    object_set_px_y_in_screen(&g.objects[object], y);       /* WR8 of y_lo */
}

/*
 * @routine 25D3:0A5 Scene5CCommandStartListAndClear
 * @routine 25D3:0B9 Scene5CCommandStartList
 * @routine 1E61:0CB Scene0ECommandStartList
 * @routine 20BC:0CF Scene0CCommandStartList
 * @routine 224B:0AD Scene02CommandStartListAndClear
 * @routine 224B:0C8 Scene02CommandStartScript1
 * @routine 224B:0D0 Scene02CommandStartScript2
 * @routine 224B:0D8 Scene02CommandStartScript3
 * @routine 224B:0E0 Scene02CommandPlayAdpcm
 * @routine 224B:0E8 Scene02CommandCdPlay
 * @routine 224B:0F0 Scene02CommandPlaceKind
 * @routine 224B:0FF Scene02CommandPlaceNext
 * @routine 224B:119 Scene02CommandPlaceFrame
 * @routine 224B:12E Scene02CommandPlaceTimed
 * @routine 224B:17A Scene02CommandPlaceTitleObjectA
 * @routine 224B:1A1 Scene02CommandPlaceTitleObjectB
 * @routine 1E61:0B7 Scene0ECommandStartListAndClear
 * @routine 1E61:0D2 Scene0ECommandStartScript1
 * @routine 1E61:0DA Scene0ECommandStartScript2
 * @routine 1E61:0E2 Scene0ECommandStartScript3
 * @routine 1E61:0EA Scene0ECommandPlayAdpcm
 * @routine 1E61:0F2 Scene0ECommandCdPlay
 * @routine 1E61:0FA Scene0ECommandPlaceKind
 * @routine 1E61:109 Scene0ECommandPlaceNext
 * @routine 1E61:123 Scene0ECommandPlaceFrame
 * @routine 1E61:138 Scene0ECommandPlaceTimed
 * @routine 1E61:184 Scene0ECommandPlaceTitleObjectA
 * @routine 1E61:1AB Scene0ECommandPlaceTitleObjectB
 * @routine 267B:07D Scene58CommandEnd
 * @routine 267B:0A8 Scene58CommandSubModeTwo
 * @routine 267B:0AE Scene58CommandSetScroll
 * @routine 267B:0C0 Scene58CommandStartListAndClear
 * @routine 267B:0D4 Scene58CommandStartList
 * @routine 267B:0DC Scene58CommandStartScript1
 * @routine 267B:0E4 Scene58CommandStartScript2
 * @routine 267B:0EC Scene58CommandStartScript3
 * @routine 267B:0F4 Scene58CommandPlayAdpcm
 * @routine 267B:0FC Scene58CommandCdPlay
 * @routine 267B:104 Scene58CommandPlaceKind
 * @routine 267B:113 Scene58CommandPlaceNext
 * @routine 267B:12D Scene58CommandPlaceFrame
 * @routine 267B:142 Scene58CommandPlaceTimed
 * @routine 267B:1DE Scene58CommandPlaceTitleObjectB
 * @routine 20BC:0BB Scene0CCommandStartListAndClear
 * @routine 20BC:0D6 Scene0CCommandStartScript1
 * @routine 20BC:0DE Scene0CCommandStartScript2
 * @routine 20BC:0E6 Scene0CCommandStartScript3
 * @routine 20BC:0EE Scene0CCommandPlayAdpcm
 * @routine 20BC:0F6 Scene0CCommandCdPlay
 * @routine 20BC:0FE Scene0CCommandPlaceKind
 * @routine 20BC:10D Scene0CCommandPlaceNext
 * @routine 20BC:127 Scene0CCommandPlaceFrame
 * @routine 20BC:13C Scene0CCommandPlaceTimed
 * @routine 20BC:188 Scene0CCommandPlaceTitleObjectA
 * @routine 20BC:1AF Scene0CCommandPlaceTitleObjectB
 * @routine 2703:0A2 Scene5ACommandSubModeTwo
 * @routine 2703:0A8 Scene5ACommandSetScroll
 * @routine 2703:0BA Scene5ACommandStartListAndClear
 * @routine 2703:0CE Scene5ACommandStartList
 * @routine 2703:0D6 Scene5ACommandStartScript1
 * @routine 2703:0DE Scene5ACommandStartScript2
 * @routine 2703:0E6 Scene5ACommandStartScript3
 * @routine 2703:0EE Scene5ACommandPlayAdpcm
 * @routine 2703:0F6 Scene5ACommandCdPlay
 * @routine 2703:0FE Scene5ACommandPlaceKind
 * @routine 2703:10D Scene5ACommandPlaceNext
 * @routine 2703:127 Scene5ACommandPlaceFrame
 * @routine 2703:13C Scene5ACommandPlaceTimed
 * @routine 2703:188 Scene5ACommandPlaceTitleObjectA
 * @routine 2703:1AF Scene5ACommandPlaceTitleObjectB
 * @routine 25D3:08D Scene5CCommandSubModeTwo
 * @routine 25D3:093 Scene5CCommandSetScroll
 * @routine 25D3:0C0 Scene5CCommandStartScript1
 * @routine 25D3:0C8 Scene5CCommandStartScript2
 * @routine 25D3:0D0 Scene5CCommandStartScript3
 * @routine 25D3:0D8 Scene5CCommandPlayAdpcm
 * @routine 25D3:0E0 Scene5CCommandCdPlay
 * @routine 25D3:0E8 Scene5CCommandPlaceKind
 * @routine 25D3:0F7 Scene5CCommandPlaceNext
 * @routine 25D3:111 Scene5CCommandPlaceFrame
 * @routine 25D3:126 Scene5CCommandPlaceTimed
 * @routine 25D3:172 Scene5CCommandPlaceTitleObjectA
 * @routine 25D3:199 Scene5CCommandPlaceTitleObjectB
 * @routine 224B:0C1 Scene02CommandStartList
 * WHAT IT DOES: Runs the command the script is at. Returns WAIT_ON while the command waits (the clear of the screen), and
 * false in `advance` for the end command, which does not step the script past itself.
 */
static WaitRun run_command(const CutsceneScene *s, const CutsceneStep *c, bool *advance)
{
    unsigned command = c->command;
    unsigned object;

    *advance = true;
    if (s->command != 0 && s->command(command, c))
        return WAIT_DONE;
    switch (command) {
    case COMMAND_START_LIST_AND_CLEAR:
        if (!clearing) {
            list_channel_start(0, LIST_KIND_ONCE, c->operand);
            clearing = true;
        }
        if (screen_clear() == WAIT_ON)
            return WAIT_ON;
        clearing = false;
        clear_objects();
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
        if (s->wait_for_run)
            g.game_sub_mode = SUB_MODE_WAIT_FOR_RUN;
        else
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
    case COMMAND_PLAY_ADPCM:
        voice_play(c->operand);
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
    case COMMAND_START_LIST:
        list_channel_start(0, LIST_KIND_ONCE, c->operand);
        break;
    case COMMAND_PLACE_NEXT:
        object = place_object(c);
        g.objects[object].start_arg = c->place.after[0];
        LIST_HOLDS(&g.objects[object]) = c->place.list_holds;
        g.objects[object].sprite_set = c->place.after[1];
        g.objects[object].kind = KIND_PLAY_LIST;
        dev_record_list_object((unsigned)object, c->place.list_holds, KIND_PLAY_LIST);
        break;
    case COMMAND_PLACE_TIMED:
        object = place_object(c);
        g.objects[object].frame = c->place.after[0];
        g.objects[object].sprite_set = c->place.after[1];
        g.objects[object].start_arg = c->place.after[2];
        SCENE_TIMER(&g.objects[object]) = c->place.after[3];
        g.objects[object].kind = KIND_SLIDE;
        break;
    case COMMAND_LOAD_BANKS:            /* command 15 read the loaded sound into RAM banks $10 up, for its VRAM lists to read:
                                           those lists are generated with those bytes (tools/tablegen), so nothing is left to do */
        break;
    case COMMAND_SET_SCROLL:
        /* SceneCommandSetScroll writes the scroll's X screen byte (x_hi) from the operand's high nibble and the Y screen byte
           (y_hi) from its low nibble. */
        g.scroll_x[0] = scroll_with_screen(g.scroll_x[0], (uint8_t)(c->operand >> 4));
        g.scroll_y[0] = scroll_with_screen(g.scroll_y[0], (uint8_t)(c->operand & 0x0F));
        break;
    default:
        /* The original's command table (25D3:806B, and the same in each cutscene overlay) holds one routine for each
           command. Disc words, $5C: 80A5 80C0 8068 80E8 8111 80D8 80C8 80D0 80E0 8172 8199 808D 80B9 80F7 8126 81C0 8093, then
           02A9 3185 (code bytes): 17 entries, as the overlays of $02, $0A, $0C, $0E and $5A; $58's has 19 (commands 17 and 18
           are handled by its hook above) and then 02A9 3185. */
        fault("SceneScriptStep", "command", command, s->command_count);
        break;
    }
    return WAIT_DONE;
}

/*
 * @routine 25D3:050 Scene5CScriptStep
 * @routine 25D3:041 Scene5CScriptAdvance
 * @routine 224B:049 Scene02ScriptAdvance
 * @routine 224B:058 Scene02ScriptStep
 * @routine 1E61:053 Scene0EScriptAdvance
 * @routine 1E61:062 Scene0EScriptStep
 * @routine 267B:056 Scene58ScriptAdvance
 * @routine 267B:065 Scene58ScriptStep
 * @routine 20BC:057 Scene0CScriptAdvance
 * @routine 20BC:066 Scene0CScriptStep
 * @routine 2703:054 Scene5AScriptAdvance
 * @routine 2703:063 Scene5AScriptStep
 * WHAT IT DOES: Runs the script's command when its two time bytes equal the frame counter, steps the script past it by the
 * command's length and tries the next at once.
 */
static WaitRun script_step(const CutsceneScene *s)
{
    for (;;) {
        const CutsceneStep *c = current();
        bool advance;

        if (c->time != g.scene_counter)
            return WAIT_DONE;
        if (run_command(s, c, &advance) == WAIT_ON)
            return WAIT_ON;
        if (!advance)
            return WAIT_DONE;
        /* The next command of the script the script is in now: a branch has moved it. */
        script_at++;
    }
}

/*
 * @routine 25D3:1F5 Scene5CObjectsStep
 * @routine 25D3:204 Scene5CDispatchKind
 * @routine 224B:1FD Scene02ObjectsStep
 * @routine 224B:20C Scene02DispatchKind
 * @routine 1E61:207 Scene0EObjectsStep
 * @routine 1E61:216 Scene0EDispatchKind
 * @routine 267B:250 Scene58ObjectsStep
 * @routine 267B:25F Scene58DispatchKind
 * @routine 20BC:20B Scene0CObjectsStep
 * @routine 20BC:21A Scene0CDispatchKind
 * WHAT IT DOES: Steps every object that has a kind by the handler its scene gives the kind.
 */
static void objects_step(const CutsceneScene *s)
{
    for (unsigned slot = 0; slot < SCENE_OBJECTS; slot++) {
        unsigned kind = g.objects[slot].kind;

        if (kind == 0)
            continue;
        /* The original dispatches through the overlay's table of kind routines (kind 1 first), at $8214 plus the
           overlay's shift. Disc words: $5C 0000 8293 82A9 8249 8226 8220 then 10A9 (6 entries); $02 0000 82DE 82F4 8274 8226 then
           A8BD (5); $0E 0000 83F4 840A 837E 8312 82BA 8236 825F then A8BD (8); $0C 0000 828F 82A5 8232 then A8BD (4); $0A
           0000 83A6 83BC 0000 835E 8234 82AE then A8BD (7); $5A (from $822E) 86BD 85BC 85D2 85B3 8586 8558 84CE 853A 848F 8391
           8383 82D4 82A4 8287 8248 then A8BD (15); $58 (from $826F) 87AB 86A1 86B7 8698 866B 863D 85B3 861F 8574 8476 8468 83B9 8389
           828B then A8BD (14). The words past each table are code bytes. A word 0000 (kind 1 of $5C $02 $0E $0C $0A, kind 4 of $0A)
           names no routine; no script of those overlays places those kinds (gen/cutscene_data.c: kinds placed by command 3
           are 2 to 8 only, commands 13 and 14 place kinds 2 and 3, commands 9 and 10 are not in them). */
        if (kind >= s->kind_count) {
            fault("SceneDispatchKind", "kind", kind, s->kind_count - 1);
            continue;
        }
        if (s->kinds[kind] == 0) {
            fault("SceneDispatchKind", "kind whose table word is 0000", kind, s->kind_count - 1);
            continue;
        }
        s->kinds[kind](slot);
    }
}

/*
 * @routine 25D3:01F Scene5CFrame
 * @routine 224B:027 Scene02Frame
 * @routine 1E61:031 Scene0EFrame
 * @routine 267B:028 Scene58Frame
 * @routine 20BC:035 Scene0CFrame
 * @routine 2703:028 Scene5AFrame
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
 * @routine 224B:2DE Scene02PlayListOnce
 * @routine 224B:338 Scene02FrameList
 * @routine 1E61:3F4 Scene0EPlayListOnce
 * @routine 1E61:44E Scene0EFrameList
 * @routine 20BC:2E9 Scene0CFrameList
 * @routine 25D3:2ED Scene5CFrameList
 * @routine 23F6:3A6 Scene0APlayListOnce
 * @routine 23F6:400 Scene0AFrameList
 * WHAT IT DOES: Plays the start argument's frame list once; when the list ends the object goes on a state, unless the
 * script's list number had bit 7 (the original's negative argument; LIST_HOLDS).
 */
void cutscene_list_once_by(unsigned scene, unsigned object, FrameList (*frame_list)(unsigned scene, unsigned list))
{
    Object *o = &g.objects[object];

    if (o->state != 0)
        return;
    if (object_play_list(object, frame_list(scene, o->start_arg)) != FRAME_LIST_ENDED)
        return;
    if (!LIST_HOLDS(o))
        o->state++;
}

void cutscene_play_list_once(unsigned scene, unsigned object)
{
    cutscene_list_once_by(scene, object, cutscene_frame_list);
}

/*
 * @routine 25D3:2A9 Scene5CSlideForCount
 * @routine 224B:2F4 Scene02SlideForCount
 * @routine 1E61:40A Scene0ESlideForCount
 * @routine 23F6:3BC Scene0ASlideForCount
 * WHAT IT DOES: Gives the object the speeds its start argument names, then moves it for SCENE_TIMER frames.
 */
void cutscene_slide_by(unsigned scene, unsigned object, int16_t (*speed)(unsigned scene, unsigned axis, unsigned argument))
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->vx = speed(scene, 0, o->start_arg);
        o->vy = speed(scene, 1, o->start_arg);
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    object_apply_velocity(object);
    if (--SCENE_TIMER(o) == 0)
        o->state++;
}

void cutscene_slide_for_count(unsigned scene, unsigned object)
{
    cutscene_slide_by(scene, object, cutscene_slide_speed);
}
