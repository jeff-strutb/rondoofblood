/*
 * title_screen.c: the screen's set-up sub-modes of the front end's overlay (entry 1, run in the logo mode): the
 * screen's state cleared and the title's first list and script started, the sound reset, and a stage select that
 * only a button pressed in the one frame it runs can reach.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/menu_tables.h"
#include "menu/file_menu.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/stage.h"
#include "system/state.h"
#include "system/wait.h"
#include "video/video.h"

enum {
    STAGE_SELECT_SOUND = 0x01,          /* the sound a move of the choice makes */
    BEGIN_LIST = 1,
    BEGIN_SCRIPT = 3
};

/* The objects the screen's begin clears the animation frame of (the original wrote their frame column at $2A68,
   $2A8A, $2A8B, $2A70 and $2A71). */
static const uint8_t CLEARED_FRAMES[] = { 0, 0x22, 0x23, 8, 9 };

/* The stage select's choice: the entry (0 to 22) and the character (0 or 1). Zeroed by the sound's sub-mode. */
static uint8_t select_entry, select_character;
STATE_KEEP(select_entry);
STATE_KEEP(select_character);

static unsigned begin_at;               /* 0 on entry; 1 once the screen's clear has begun */
STATE_KEEP(begin_at);

/*
 * @routine 00C1:205 TitleScreenBegin
 * WHAT IT DOES: The screen's first sub-mode: the screen's state cleared (which waits a frame), five objects' frames
 * cleared, list 1 started on list channel 0 as kind 2 and script 3 on script slot 0 as kind 1, the hold cleared, and
 * on to the next sub-mode.
 * WAITS: yes, through the screen's clear: one frame.
 */
static WaitRun title_screen_begin(void)
{
    unsigned i;

    begin_at = 1;
    if (screen_clear() == WAIT_ON)
        return WAIT_ON;
    begin_at = 0;
    for (i = 0; i < sizeof CLEARED_FRAMES; i++)
        g.objects[CLEARED_FRAMES[i]].frame = 0;
    list_channel_start(0, LIST_KIND_ONCE, BEGIN_LIST);
    script_slot_start(0, 1, BEGIN_SCRIPT);
    g.wait_timer[3] = 0;
    g.game_sub_mode++;
    return WAIT_DONE;
}

/*
 * @routine 00C1:22F TitleSoundBegin
 * @routine 00C1:265 ModeDoneAdd
 * WHAT IT DOES: The screen's second sub-mode: the stage select's choice cleared, sound command $FD sent, the stage
 * cleared, and the mode's done count counted up (the sub-mode goes on, too).
 * WAITS: no.
 */
static void title_sound_begin(void)
{
    select_entry = 0;
    select_character = 0;
    sound_balance(true);                /* the driver's second balance table (command $FD) */
    g.game_sub_mode++;
    g.stage = STAGE_FIRST;
    g.mode_done++;
}

/*
 * @routine 00C1:278 StageSelectToggleCharacter
 * WHAT IT DOES: Nothing reaches it (the instruction before it is a branch past it): it would change the choice's
 * character and play sound 1. Not converted.
 */

/* @routine 00C1:287 StageSelectStage: the entry's string drawn after the choice moved. */
static void stage_select_draw(void)
{
    menu_draw_file_text(menu_stage_select_text(select_entry));
}

/*
 * @routine 00C1:26A StageSelectMove
 * @routine 00C1:287 StageSelectStage
 * WHAT IT DOES: The stage select's pad: up or down moves the entry (down one up, up one down, wrapping over the 23
 * entries), plays sound 1 and draws the entry's string; anything else does nothing.
 * WAITS: no.
 */
static void stage_select_move(void)
{
    uint8_t pad = pad_pressed(0) & (PAD_UP | PAD_DOWN);

    if (pad == 0)
        return;
    sound_play(STAGE_SELECT_SOUND);
    if (pad & PAD_DOWN) {
        if (++select_entry == STAGE_SELECT_ENTRIES)
            select_entry = 0;
    } else {
        if (select_entry-- == 0)
            select_entry = STAGE_SELECT_ENTRIES - 1;
    }
    stage_select_draw();
}

/*
 * @routine 00C1:240 StageSelectStep
 * WHAT IT DOES: A frame of the stage select: button I or RUN starts the entry chosen (its stage to g.stage, the
 * character to g.character, the character's sound, and the mode is done); entry 0 with character 1 cannot be
 * picked. Otherwise the pad moves the choice.
 * WAITS: no.
 */
static void stage_select_step(void)
{
    if ((pad_pressed(0) & (PAD_I | PAD_RUN)) == 0 || ((select_character ^ 1) | select_entry) == 0) {
        stage_select_move();
        return;
    }
    g.stage = menu_stage_select_stage(select_entry);
    g.character = select_character;
    sound_play(menu_stage_select_voice(select_character));
    g.mode_done++;
}

/*
 * @routine 00C1:003 TitleScreenEntry
 * @routine 00C1:1F8 TitleScreenStep
 * WHAT IT DOES: One frame of the screen's set-up: the sub-mode g.game_sub_mode names (0 begin, 1 sound, 2 the stage
 * select).
 * WAITS: yes, through the screen's begin.
 */
WaitRun title_screen_frame(void)
{
    if (begin_at != 0)
        return title_screen_begin();    /* the screen's clear is waited for: go on from it */
    switch (g.game_sub_mode) {
    case 0:
        return title_screen_begin();
    case 1:
        title_sound_begin();
        break;
    case 2:
        stage_select_step();
        break;
    default:
        /* the original's table (00C1:81FF) holds 3 words, sub-modes 0 to 2; the next two (0x0920, 0x9C40) are not code of the routine */
        fault("title_screen_frame", "sub-mode", g.game_sub_mode, 3);
        break;
    }
    return WAIT_DONE;
}
