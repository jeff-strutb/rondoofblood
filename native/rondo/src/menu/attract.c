/*
 * attract.c: the attract scene (the title mode, 2): its sub-modes, one a frame by g.game_sub_mode, and the scene's
 * script, a list of commands the scene's frame counter runs when their time comes. The counter is two bytes,
 * wait_timer[2] (low) and wait_timer[3] (high). A script command is a byte, two time bytes and operands; its length
 * comes from the overlay's table (data/menu_tables.h). The scene's objects are scene_objects.c's.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/menu_tables.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/state.h"
#include "system/wait.h"
#include "video/video.h"

enum {
    COUNTER_LOW = 2,                    /* g.wait_timer[2] and [3]: the scene's frame counter */
    COUNTER_HIGH = 3,
    OPERAND = 3,                        /* the offset of a command's first operand */
    BLINK_OBJECT = 0,                   /* the object whose frame the end's blink flips */
    BLINK_FLIP = 0x3F,
    BLINK_MASK = 0x0F,
    BLINK_HOLD = 0x40,
    SCRIPT_BLINK_OFF = 8,
    SCRIPT_BLINK_ON = 9,
    SOUND_ATTRACT_END = 0x7A,
    SUB_START = 2,                      /* the sub-mode a script command and a start press go to */
    SUB_END_COUNT = 4,
    SUB_BLINK = 5,
    ATTRACT_HOLD = 0x80,
    FADE_TYPE = 0x0C,                   /* the CD fade a start press begins */
    END_HOLD_SCRIPT = 7,
    TITLE_OBJECT_A = 0x2E,
    TITLE_OBJECT_B = 0x2F,
    TITLE_A_Y = 0xC8,
    TITLE_B_Y = 0xD8,
    NO_COMMAND = 0xFF
};

static unsigned script_at;              /* the script's position: an index into the scene's script bytes */
static unsigned reset_at;               /* 0 on entry; 1 once a game reset has begun (the sub-modes that wait) */
static bool script_waiting;             /* a command waited: the frame goes on from it, without counting again */
static unsigned command_at;             /* where the waiting command stopped */

/* The script byte `offset` past the position. */
static uint8_t script(unsigned offset)
{
    return menu_script_byte(script_at + offset);
}

/*
 * @routine 00C1:7CC AttractFrameTick
 * WHAT IT DOES: Counts one frame of the attract scene on its two-byte frame counter.
 * WAITS: no.
 */
static void frame_tick(void)
{
    if (++g.wait_timer[COUNTER_LOW] == 0)
        g.wait_timer[COUNTER_HIGH]++;
}

/*
 * @routine 00C2:0F7 ClearAllObjects
 * WHAT IT DOES: Empties all 88 object slots, the scene script's way of clearing the scene.
 * WAITS: no.
 */
static void clear_all_objects(void)
{
    unsigned slot;

    for (slot = 0; slot < OBJECT_SLOTS; slot++)
        object_clear(slot);
}

/*
 * @routine 00C2:101 ScriptPlaceObject
 * WHAT IT DOES: Empties an object and gives it the place the command's four bytes name (X low and high, Y low and
 * high, at offsets 4 to 7).
 * WAITS: no.
 */
static Object *place_object(unsigned object)
{
    Object *o;

    object_clear(object);
    o = &g.objects[object];
    object_set_px_x(o, (uint16_t)(script(4) | script(5) << 8));     /* a cleared object: the fractions are zero */
    object_set_px_y(o, (uint16_t)(script(6) | script(7) << 8));
    return o;
}

/* The two title objects of the script: emptied, one added to their kind (they become kind 1, the glyph objects), and
   four operands. */
static void place_title_object(unsigned object, uint8_t y_low)
{
    Object *o;

    object_clear(object);
    o = &g.objects[object];
    o->kind++;
    o->start_arg = script(OPERAND);
    GLYPH_STRING(o) = script(4);
    GLYPH_WAIT_LOW(o) = script(5);
    GLYPH_WAIT_HIGH(o) = script(6);
    object_set_y_low(o, y_low);
}

/*
 * What a command does. Returns WAIT_ON when it waits, and sets `advance` false for the command that ends the
 * script's run for the frame (the hold before the end).
 *
 * @routine 00C2:047 ScriptSaveReadAndState
 * @routine 00C2:052 ScriptSound
 * @routine 00C2:059 ScriptStartListAndClear
 * @routine 00C2:066 ScriptStartList
 * @routine 00C2:06D ScriptStartSlotKind1
 * @routine 00C2:074 ScriptStartSlotKind2
 * @routine 00C2:07B ScriptStartSlotKind3
 * @routine 00C2:083 ScriptPlayAdpcm
 * @routine 00C2:08B ScriptPlayTrack
 * @routine 00C2:093 ScriptPlaceObjectState
 * @routine 00C2:0A2 ScriptPlaceObjectKind2
 * @routine 00C2:0BC ScriptPlaceObjectFrame
 * @routine 00C2:0D1 ScriptPlaceObjectTimed
 * @routine 00C2:11D ScriptPlaceTitleObjectA
 * @routine 00C2:144 ScriptPlaceTitleObjectB
 * @routine 00C1:7DD AttractHoldBeforeEnd
 * WHAT IT DOES: The sixteen commands of the scene script: 0 starts list channel 0 with the operand's list, clears
 * the screen's state and every object; 1, 6 and 7 start script slot 0 as kind 1, 2 and 3 with the operand's script;
 * 2 holds before the end; 3, 4, 13 and 14 place an object (the operand's slot) with its kind, frame, sprite set,
 * start argument and count from the next operands; 5 plays the operand's sound as ADPCM; 8 plays the operand's CD
 * track once; 9 and 10 start the title's two glyph objects; 11 marks the save read and sets sub-mode 2; 12 starts
 * list channel 0; 15 gives the sound driver the operand.
 * WAITS: yes, command 0 through the screen's clear: one frame.
 */
static WaitRun script_command(uint8_t command, bool *advance)
{
    Object *o;

    *advance = true;
    switch (command) {
    case 0:
        if (command_at == 0) {
            list_channel_start(0, 2, script(OPERAND));
            command_at = 1;
        }
        if (screen_clear() == WAIT_ON)
            return WAIT_ON;
        command_at = 0;
        clear_all_objects();
        break;
    case 1:
        script_slot_start(0, 1, script(OPERAND));
        break;
    case 2:
        g.game_sub_mode = SUB_END_COUNT;
        g.wait_timer[COUNTER_LOW] = BLINK_HOLD;
        g.objects[8].kind = 0;
        g.objects[9].kind = 0;
        script_slot_start(0, 2, END_HOLD_SCRIPT);
        *advance = false;
        break;
    case 3:
        o = place_object(script(OPERAND));
        o->kind = script(8);
        break;
    case 4:
        o = place_object(script(OPERAND));
        o->frame = script(8);
        o->sprite_set = script(9);
        break;
    case 5:
        voice_play(script(OPERAND));
        break;
    case 6:
        script_slot_start(0, 2, script(OPERAND));
        break;
    case 7:
        script_slot_start(0, 3, script(OPERAND));
        break;
    case 8:
        music_track(script(OPERAND), false);
        break;
    case 9:
        place_title_object(TITLE_OBJECT_A, TITLE_A_Y);
        break;
    case 10:
        place_title_object(TITLE_OBJECT_B, TITLE_B_Y);
        break;
    case 11:
        g.title_save_read = 1;
        g.game_sub_mode = SUB_START;
        break;
    case 12:
        list_channel_start(0, 2, script(OPERAND));
        break;
    case 13:
        o = place_object(script(OPERAND));
        o->start_arg = script(8);
        o->sprite_set = script(9);
        o->kind = 2;
        break;
    case 14:
        o = place_object(script(OPERAND));
        o->frame = script(8);
        o->sprite_set = script(9);
        o->start_arg = script(10);
        SCENE_TIMER(o) = script(11);
        o->kind = 3;
        break;
    default:
        sound_play(script(OPERAND));
        break;
    }
    return WAIT_DONE;
}

/*
 * @routine 00C2:000 ScriptAdvance
 * @routine 00C2:00F ScriptStep
 * WHAT IT DOES: Runs the scene script's commands whose time has come (the two time bytes after the command byte
 * equal the scene's frame counter), one after another: after a command the script goes on past it (by its length)
 * and tests the next. Stops at the first command that is not due.
 * WAITS: yes, through a command that waits.
 */
static WaitRun script_step(void)
{
    for (;;) {
        uint8_t command;
        bool advance;

        if (!script_waiting) {
            if (script(1) != g.wait_timer[COUNTER_LOW] || script(2) != g.wait_timer[COUNTER_HIGH])
                return WAIT_DONE;
        }
        command = script(0);
        script_waiting = false;
        if (script_command(command, &advance) == WAIT_ON) {
            script_waiting = true;
            return WAIT_ON;
        }
        if (!advance)
            return WAIT_DONE;
        script_at += menu_script_length(command);
    }
}

/* A frame of the scene's script: the frame counted (unless this frame goes on from a wait) and the script stepped. */
static WaitRun script_frame(void)
{
    if (!script_waiting)
        frame_tick();
    return script_step();
}

/* The game reset the sub-modes that wait begin with (ResetGameState: a frame's wait, then the state wiped). */
static WaitRun reset_game(void)
{
    reset_at = 1;
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    reset_at = 0;
    return WAIT_DONE;
}

/*
 * @routine 00C1:71A AttractBegin
 * WHAT IT DOES: Starts the attract scene: the game state is wiped, the scene's script is set to run from its start,
 * its frame counter to $FFFF (so that the first tick brings it to 0) and the mode goes on to its next state.
 * WAITS: yes, through the game's reset: one frame.
 */
static WaitRun attract_begin(void)
{
    if (reset_game() == WAIT_ON)
        return WAIT_ON;
    script_at = menu_script_start(SCRIPT_ATTRACT);
    g.wait_timer[COUNTER_LOW] = 0xFF;
    g.wait_timer[COUNTER_HIGH] = 0xFF;
    g.game_sub_mode++;
    return WAIT_DONE;
}

/*
 * @routine 00C1:742 AttractWaitStart
 * WHAT IT DOES: An attract frame that waits for the save file to have been read and RUN to be pressed: the frame
 * counted and the script stepped; then, once the save is read and RUN is down, the script goes back to its restart
 * place, the counter to $FFFF, the sub-mode on, and the CD audio fades out.
 * WAITS: yes, through the script's commands.
 */
static WaitRun attract_wait_start(void)
{
    if (script_frame() == WAIT_ON)
        return WAIT_ON;
    if (g.title_save_read == 0 || (pad_pressed(0) & PAD_RUN) == 0)
        return WAIT_DONE;
    script_at = menu_script_start(SCRIPT_RESTART);
    g.wait_timer[COUNTER_LOW] = 0xFF;
    g.wait_timer[COUNTER_HIGH] = 0xFF;
    g.game_sub_mode++;
    music_fade(FADE_TYPE);
    return WAIT_DONE;
}

/*
 * @routine 00C1:769 AttractStartCheck
 * WHAT IT DOES: An attract frame in its second sub-mode: the frame counted and the script stepped; on RUN the
 * scene's music is cut (sound command $7A), the counter set to $0080 high byte 0, the two blink objects cleared, and
 * the sub-mode set to 5.
 * WAITS: yes, through the script's commands.
 */
static WaitRun attract_start_check(void)
{
    if (script_frame() == WAIT_ON)
        return WAIT_ON;
    if ((pad_pressed(0) & PAD_RUN) == 0)
        return WAIT_DONE;
    sound_play(SOUND_ATTRACT_END);
    g.wait_timer[COUNTER_LOW] = ATTRACT_HOLD;
    g.wait_timer[COUNTER_HIGH] = 0;
    g.objects[8].kind = 0;
    g.objects[8].frame = 0;
    g.objects[9].kind = 0;
    g.objects[9].frame = 0;
    g.game_sub_mode = SUB_BLINK;
    return WAIT_DONE;
}

/*
 * @routine 00C1:72E AttractRestart
 * WHAT IT DOES: The attract mode's sub-mode 3: the game state is wiped, the script goes back to its restart place,
 * its frame counter to $FFFF, and the mode steps back to sub-mode 2. No script or routine found sets sub-mode 3.
 * WAITS: yes, through the game's reset: one frame.
 */
static WaitRun attract_restart(void)
{
    if (reset_game() == WAIT_ON)
        return WAIT_ON;
    script_at = menu_script_start(SCRIPT_RESTART);
    g.wait_timer[COUNTER_LOW] = 0xFF;
    g.wait_timer[COUNTER_HIGH] = 0xFF;
    g.game_sub_mode--;
    return WAIT_DONE;
}

/*
 * @routine 00C1:7D3 AttractEndCountdown
 * WHAT IT DOES: The attract scene's last state: counts the frame counter's low byte down, and when it runs out wipes
 * the game state and takes the scene's done mark back off.
 * WAITS: yes, through the game's reset: one frame.
 */
static WaitRun attract_end_countdown(void)
{
    if (reset_at == 0 && --g.wait_timer[COUNTER_LOW] != 0)
        return WAIT_DONE;
    if (reset_game() == WAIT_ON)
        return WAIT_ON;
    g.mode_done--;
    return WAIT_DONE;
}

/*
 * @routine 00C1:792 AttractBlink
 * WHAT IT DOES: The attract scene's last state before the end: every 16th frame, while its step is 0, flips the six
 * low bits of the blink object's frame; counts the frame counter down, and on 0 goes through three steps: the first
 * clears the frame and starts script 8, the second starts script 9 (each with $40 frames), the third counts the
 * mode done.
 * WAITS: no.
 */
static void attract_blink(void)
{
    if ((g.frame_tick & BLINK_MASK) == 0 && g.wait_timer[COUNTER_HIGH] == 0)
        g.objects[BLINK_OBJECT].frame ^= BLINK_FLIP;
    if (--g.wait_timer[COUNTER_LOW] != 0)
        return;
    switch (++g.wait_timer[COUNTER_HIGH]) {
    case 1:
        g.wait_timer[COUNTER_LOW] = BLINK_HOLD;
        g.objects[BLINK_OBJECT].frame = 0;
        script_slot_start(0, 2, SCRIPT_BLINK_OFF);
        break;
    case 2:
        g.wait_timer[COUNTER_LOW] = BLINK_HOLD;
        script_slot_start(0, 2, SCRIPT_BLINK_ON);
        break;
    default:
        g.mode_done++;
        break;
    }
}

/*
 * @routine 00C1:006 AttractEntry
 * @routine 00C1:700 AttractStep
 * WHAT IT DOES: One frame of the attract scene: the sub-mode g.game_sub_mode names (0 begin, 1 wait for RUN, 2 check
 * RUN, 3 restart, 4 the end count, 5 the blink).
 * WAITS: yes, through begin, restart and the end count (the game's reset), and through the script.
 */
WaitRun attract_frame(void)
{
    switch (g.game_sub_mode) {
    case 0:
        return attract_begin();
    case 1:
        return attract_wait_start();
    case 2:
        return attract_start_check();
    case 3:
        return attract_restart();
    case SUB_END_COUNT:
        return attract_end_countdown();
    case SUB_BLINK:
        attract_blink();
        return WAIT_DONE;
    default:
        menu_unconverted("an attract sub-mode past the table");
        return WAIT_DONE;
    }
}
