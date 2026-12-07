/*
 * menu_tables.h: the tables of the front end's overlay (the title, the opening, the attract scene, the file menu), as typed readers.
 *
 * The original read these from the overlay it loaded for the scene (scene 4's reads, from the disc's sector $C1) by address. They
 * are generated at build time (tools/tablegen/gen_menu.c into gen/menu_data.c, schema menu_data.h) and the game asks for what a
 * table holds. Each reader's comment names the routine of the record that read it; menu_data.h says how each table's index range
 * was found. An index outside it is the caller's mistake: the reader ends the run with a message.
 */
#ifndef RONDO_MENU_TABLES_H
#define RONDO_MENU_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/cutscene_tables.h"
#include "data/effect_lists.h"
#include "data/file_menu_tables.h"
#include "data/frame_list.h"
#include "data/video_places.h"
#include "data/video_tables.h"
#include "data/vram_list.h"
#include "npce/font.h"

/* ---- the scene script of the title and the attract scene (ScriptStep, menu/attract.c) ----
   A script is a list of commands: the command number, the frame counter's two bytes it runs at, and operands (CutsceneStep, the
   cutscene engine's own record: its commands 3, 4, 13 and 14 place an object, 9 and 10 the title's two glyph objects, every
   other has one operand). The two scripts lie one after the other; a position is an index into them, and a script ends at its
   end command (command 2), which the engine never steps past. */
#define SCRIPT_COMMANDS 16
typedef enum ScriptStart {
    SCRIPT_ATTRACT = 0,                 /* where AttractBegin sets the script ($8F98) */
    SCRIPT_RESTART                      /* where AttractRestart and AttractWaitStart set it ($9192) */
} ScriptStart;

unsigned menu_script_start(ScriptStart which);
const CutsceneStep *menu_script_step(unsigned position);

/* ---- the scene objects' tables (ObjectFrameList, ScatterDebris, SlideForCount) ---- */
#define FRAME_LIST_COUNT 15
/* The animation list number `list` (ObjectFrameListAt: the table at $8EED of word pointers). Only the lists the scene's objects
   play are there. */
FrameList menu_frame_list(unsigned list);
#define DEBRIS_PIECES 27
/* Piece `piece` (0 to 26) of the scattered debris: its X place (which is also its X speed, less $80, doubled), its Y place, the
   whole pixels of its Y speed (the high byte of the 8.8 speed) and its frame (ScatterDebris: the table at $8BFE, four bytes each;
   the pieces are the objects $1E down to $04). */
typedef struct DebrisPiece {
    uint8_t x, y, frame;
    int8_t y_speed;                     /* whole pixels a frame, signed */
    int16_t vx;                         /* its X speed: the place byte less $80, signed, doubled */
} DebrisPiece;
DebrisPiece menu_debris(unsigned piece);
/* SlideForCount's speed (8.8, whole: a whole number of pixels a frame) on `axis` (0 X, 1 Y) for a start argument (0 up, 1 left). */
int16_t menu_slide_speed(unsigned axis, unsigned argument);

/* ---- the stage select (StageSelectStep, menu/title_screen.c) ---- */
#define STAGE_SELECT_ENTRIES 23
uint8_t menu_stage_select_stage(unsigned entry);       /* the stage of an entry (the table at $82BE) */
/* The stage select's text for an entry: its map place and tile place, then its glyph codes (menu_draw_file_text). */
const FileMenuText *menu_stage_select_text(unsigned entry);
uint8_t menu_stage_select_voice(unsigned character);   /* the sound a character's pick plays (the table at $8268) */

/* ---- the palette effects' lists (the overlay's second half, sectors $C5 to $C8: EffectStep and its kinds, menu/effects.c) ---- */
/* The list of a kind 1 effect (lists of packed palettes), of a kind 2 (palettes to fade), of a kind 3 (palettes to darken) and the
   colour of a kind 4, by the effect's list number: only the lists the front end starts are there. */
const EffectPaletteList *menu_effect_list(uint8_t list);
const EffectFadeList *menu_effect_fade_list(uint8_t list);
const EffectShadeList *menu_effect_shade_list(uint8_t list);
const EffectColour *menu_effect_colour(uint8_t list);

/* The video-memory list a number names (VramListFromIndex, VramListFromTableA): only the lists the front end's channels run are
   there. The list is for vram_pieces_run. */
VramPieceList menu_vram_list(uint8_t number);

/* ---- the file menu's start stages (FileMenuCharacterPage, menu/file_menu.c) ---- */
#define START_STAGE_ENTRIES 13
/* The stage a game starts at for a slot's progress (0 to 12): the table at $9574, or, when pads 1 and 3 hold nothing but
   button I and pad 2 holds $8E, the table at $9581. */
uint8_t menu_start_stage(unsigned progress, bool held_code);

/* ---- the list channels' lists of copies (RunListChannel, menu/list_channels.c) ----
   A kind 3 channel steps a list of copies inside video memory. A list is steps, each a hold, a copy, a restart (the list starts
   over) or the end (the channel is freed); the channel keeps the index of the step it is at. A list ends at its first end or
   restart step. */
typedef struct OverlayCopyStep {
    CopyStepKind kind;
    uint8_t hold;                       /* COPY_STEP_HOLD: the frames to wait */
    uint8_t from_tiles, to_tiles;       /* each side is tile words (from `tile_*`) or map entries (from `map_*`) */
    TileWord tile_from, tile_to;
    uint16_t map_from, map_to;          /* map entries, made places at the map's width when the step runs */
    unsigned count;                     /* the words copied, as the list held it (0 is 256) */
} OverlayCopyStep;
typedef struct OverlayCopyList {
    const OverlayCopyStep *steps;
    unsigned count;
} OverlayCopyList;
/* The list of copies a kind 3 channel's list number names (the table at $829F); only the lists the front end starts are there. */
const OverlayCopyList *menu_copy_list(uint8_t list);

/* ---- the glyph objects' tables (the scene's third read, its last bank: GlyphRevealNext and its neighbours, menu/glyph_objects.c) ---- */
/* The string a glyph object draws, by its string number: the place (the object's X pixel), then its glyph codes (a code's first
   byte is never 0). Only the strings the scene's script gives its two title objects are there. */
typedef struct MenuGlyphString {
    uint16_t x;
    uint8_t count;                      /* at least 1 */
    const uint16_t *codes;
} MenuGlyphString;
const MenuGlyphString *menu_glyph_string(uint8_t index);
/* The video address a glyph object's block of tiles starts at, by its start argument. */
TileWord menu_glyph_place(unsigned argument);
/* The tile a glyph's step draws into, by the glyph's count (the table of glyph numbers). */
uint8_t menu_glyph_number(unsigned step);
/* The frame and the sprite set a glyph object takes when its text is done, by its start argument. */
uint8_t menu_glyph_frame(unsigned argument);
uint8_t menu_glyph_sprite_set(unsigned argument);

/* ---- the font (decision 5): the glyphs of the game's text, as npce_font; `dots` 12 or 16. The run ends with a
   message at the first use when the package has no font. The glyphs the card refused are not in it. ---- */
const npce_font *menu_font(unsigned dots);

#endif
