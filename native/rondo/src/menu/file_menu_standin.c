/*
 * file_menu_standin.c: A STAND-IN for the file menu (the title overlay's fifth entry, mode 4), until stage 7 converts the
 * real one. It stands for the menu's path to a new game: a slot picked, the character page's start item ($13), the leave
 * page. It sets what that path leaves for a new game with Richter on slot 0 and nothing more; it draws nothing, reads no
 * pad and types no name. It names itself once on stderr. Stage 7 deletes this file whole (docs/rondo/native/STANDINS.md).
 *
 * @routine 00C3:1E2 FileMenuFrame (the entry at $800C, $91E2)
 * @routine 00C3:4B2 FileMenuCharacterPage (the start item, page 7: src/rondo/menu/file_menu.c:1457 to 1507)
 * @routine 00E0:31D FileMenuLeaveStep (page $10: src/rondo/menu/file_menu.c:4636 to 4757)
 * @routine 00DD:699 SlotToWorkArea (src/rondo/menu/file_select.c:902)
 * WHAT IT DOES: A frame of the stand-in. First frame: picks slot 0 (file_menu.c:2972's g.save_slot), takes the slot's
 * character and the start stage for its progress (file_menu.c:1470-1494), marks its first game started and asks for the
 * intro scenes (file_menu.c:1496-1505), fades the CD (the leave page's step 0, :4664), blanks the screen's first row of
 * tiles at video word $1100 (:4726-4736), and wipes the game state, which waits (game_reset). Then, as the leave page's
 * last step: the slot copied to its work area, the save written (a slot picked), and the mode done (:4742-4756).
 * WAITS: yes, through the game's reset.
 */
#include <stdint.h>
#include <stdio.h>

#include "audio/audio.h"
#include "data/data.h"
#include "data/menu_tables.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/save.h"
#include "system/state.h"
#include "video/video.h"

enum {
    SLOT = 0,                           /* the slot the stand-in picks */
    ASK_FOR_INTRO = 0,                  /* 1 once stage 7 converts the intro scenes (mode 10) */
    CD_FADE = 0x0C,                     /* the leave page's CD fade (file_menu.c:4664) */
    FIRST_ROW_TILES = 0x1100,           /* the screen's first row of tiles, blanked (file_menu.c:4726) */
    FIRST_ROW_WORDS = 0x10,
    EVENT_INTRO = 0x08,                 /* bit 3 of g.mode_events: the intro scenes (file_menu.c:1504) */
    SLOT_INTRO_SEEN = 0x24,             /* a slot's byte: 1 once its first game has been started (file_menu.c:1390) */
    HELD_PAD_2 = 0x8E,                  /* the code on pad 2 that picks the other start stages (file_menu.c:1485) */
    SLOT_BYTES_COPIED = 5,              /* the work area's four groups of five bytes (file_select.c:915) */
    WORK_GROUPS = 4,
    SLOT_CONTINUES = 0x1D,
    SLOT_STAGES_REACHED = 0x01,
    SLOT_STAGES_VISITED = 0x0B,         /* the third and fourth groups: StagesVisited (ram.h:361) */
    SLOT_GROUP_STEP = 5
};

static unsigned at;                     /* 0 on entry; 1 once the game's reset has begun */

/*
 * @routine 00DD:699 SlotToWorkArea
 * WHAT IT DOES: Copies the chosen save slot's bytes the stage code reads into their work area: the character, the two
 * continues bytes, the stage bits reached (two groups of five) and visited (two groups of five).
 * WAITS: no.
 */
static void slot_to_work_area(void)
{
    const uint8_t *slot = &g.save_file.bytes[save_slot_offset(g.save_slot)];
    unsigned i;

    g.progress_character = slot[SAVE_CHARACTER];
    g.continues = (uint16_t)(slot[SLOT_CONTINUES] | slot[SLOT_CONTINUES + 1] << 8);
    for (i = 0; i < SLOT_BYTES_COPIED; i++) {
        g.stages_reached[i] = slot[SLOT_STAGES_REACHED + i];
        g.stages_reached[SLOT_BYTES_COPIED + i] = slot[SLOT_STAGES_REACHED + SLOT_GROUP_STEP + i];
        g.stages_visited[i] = slot[SLOT_STAGES_VISITED + i];
        g.stages_visited[SLOT_BYTES_COPIED + i] = slot[SLOT_STAGES_VISITED + SLOT_GROUP_STEP + i];
    }
}

/* The character page's start item ($13) for the slot picked: what it sets before the leave page runs. */
static void start_game(void)
{
    uint8_t *slot = &g.save_file.bytes[save_slot_offset(SLOT)];
    unsigned progress = g.menu_slot_progress[SLOT];
    bool held_code = ((pad_held(0) | pad_held(2)) & 0xFE) == 0 && pad_held(1) == HELD_PAD_2;

    g.save_slot = SLOT;
    g.character = g.menu_slot_character[SLOT];
    g.stage = menu_start_stage(progress, false);
    if (held_code)
        g.stage = menu_start_stage(progress, true);
    if (slot[SLOT_INTRO_SEEN] == 0) {
        slot[SLOT_INTRO_SEEN]++;
        /* The record asks for the intro scenes on a slot's first game (g.mode_events bit 3: mode 4 then loads the screens'
           scenes and goes to mode 10, the cutscene overlay, stage 7's). That overlay is not converted, so until stage 7 the
           stand-in plays the game as a slot whose intro has been seen: the byte is set and the bit is not. */
        if (ASK_FOR_INTRO)
            g.mode_events |= EVENT_INTRO;
    }
}

/*
 * @routine 00C3:1E2 FileMenuFrame
 * WHAT IT DOES: See the file's header: the stand-in for the whole file menu's frame (title overlay entry 4).
 */
WaitRun stage_load_frame(void)
{
    if (at == 0) {
        menu_unconverted("the file menu (FileMenuFrame): a stand-in starts a new game with Richter on slot 0");
        start_game();
        music_fade(CD_FADE);
        vram_fill(FIRST_ROW_TILES, 0, FIRST_ROW_WORDS);
    }
    at = 1;
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    at = 0;
    slot_to_work_area();
    if (!(g.save_slot & 0x80))
        save_write();
    g.mode_done++;
    return WAIT_DONE;
}
