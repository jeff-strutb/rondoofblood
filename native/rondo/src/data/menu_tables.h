/*
 * menu_tables.h: the tables of the front end's overlay (the title, the opening, the attract scene), as typed readers.
 *
 * The original read these from the overlay it loaded for the scene (scene 4's first read, eight sectors from the
 * disc's sector $C1) by address. Where each lies in that overlay is written once, in menu_tables.c; the rest of the
 * game asks for what a table holds. Each reader's comment names the routine of the record that read it.
 */
#ifndef RONDO_MENU_TABLES_H
#define RONDO_MENU_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/video_tables.h"
#include "npce/font.h"

/* Reads the overlay's bytes through data/ once (at the first use of any reader below); ends the run with a message
   when they are missing. */
void menu_tables_load(void);

/* ---- the scene script of the title and the attract scene (ScriptStep, src/rondo/menu/attract.c) ----
   A script is a list of commands in the overlay: a command byte, two time bytes (the frame counter's low and high
   bytes the command runs at), and operands. A position is an index into the list's bytes. */
#define SCRIPT_COMMANDS 16
typedef enum ScriptStart {
    SCRIPT_ATTRACT = 0,                 /* where AttractBegin sets the script ($8F98) */
    SCRIPT_RESTART                      /* where AttractRestart and AttractWaitStart set it ($9192) */
} ScriptStart;

unsigned menu_script_start(ScriptStart which);
uint8_t menu_script_byte(unsigned position);
uint8_t menu_script_length(uint8_t command);           /* a command's length in bytes (the table at $87F0) */

/* ---- the scene objects' tables (ObjectFrameList, ScatterDebris, SlideForCount) ---- */
#define FRAME_LIST_COUNT 15
/* The pairs (frames to hold, frame) of list `list`, ended by a pair whose hold is 0 (ObjectFrameListAt: the table at
   $8EED of word pointers). */
const uint8_t *menu_frame_list(unsigned list);
#define DEBRIS_PIECES 27
/* Piece `piece` (0 to 26) of the scattered debris: its X place (which is also its X speed, less $80, doubled), its Y
   place, the whole pixels of its Y speed (the high byte of the 8.8 speed) and its frame (ScatterDebris: the table at $8BFE, four bytes each; the pieces
   are the objects $1E down to $04). */
typedef struct DebrisPiece {
    uint8_t x, y, y_speed_whole, frame;
} DebrisPiece;
DebrisPiece menu_debris(unsigned piece);
/* SlideForCount's speed on `axis` (0 X, 1 Y) for a start argument (0 up, 1 left): the high byte of the velocity. */
uint8_t menu_slide_speed(unsigned axis, unsigned argument);

/* ---- the stage select (StageSelectStep, src/rondo/menu/title_steps.c) ---- */
#define STAGE_SELECT_ENTRIES 23
uint8_t menu_stage_select_stage(unsigned entry);       /* the stage of an entry (the table at $82BE) */
/* The stage select's string for an entry (its map place and tile place, then glyph codes until a zero byte): the text
   menu_draw_glyph_text draws. */
const uint8_t *menu_stage_select_string(unsigned entry);
uint8_t menu_stage_select_voice(unsigned character);   /* the sound a character's pick plays (the table at $8268) */

/* ---- the palette effects' lists (the overlay's second half, sectors $C5 to $C8: EffectStep and its kinds,
   src/rondo/menu/effect_slots_census.c, the 00C5 layout) ---- */
/* The list of a kind 1 effect (lists of packed palettes), of a kind 2 (palettes to fade) and of a kind 3 (palettes to
   darken), by the effect's list number: a number with its top bit set picks from the overlay's table of negative
   numbers (kinds 1 and 2), else from the table the overlay's pointer names. */
const uint8_t *menu_effect_list(uint8_t list);
const uint8_t *menu_effect_fade_list(uint8_t list);
const uint8_t *menu_effect_shade_list(uint8_t list);
/* The four bytes a kind 4 effect writes (a colour address, then the colour's two bytes). */
const uint8_t *menu_effect_colour(uint8_t list);
/* The blocks of a packed palette, from the pointer word at `pointer` (the two bytes of a list entry that name them). */
const uint8_t *menu_effect_blocks(const uint8_t *pointer);
/* Kind 5's colours: the colour word at byte `index` of the table, and the list of palettes it fills (colour address
   words, ended by a first byte of $FF). */
uint16_t menu_effect_flash_colour(unsigned index);
const uint8_t *menu_effect_flash_palettes(void);

/* The video-memory list a number names (VramListFromIndex, VramListFromTableA): a number below $80 by the table the
   overlay's pointer names, else by the overlay's second table. The list is for vram_list_run. */
VramList menu_vram_list(uint8_t number);

/* ---- the file menu's start stages (FileMenuCharacterPage, src/rondo/menu/file_menu.c:1388) ---- */
#define START_STAGE_ENTRIES 13
/* The stage a game starts at for a slot's progress (0 to 12): the table at $9574, or, when pads 1 and 3 hold nothing but
   button I and pad 2 holds $8E, the table at $9581. */
uint8_t menu_start_stage(unsigned progress, bool held_code);

/* ---- the list channels' tables (RunListChannel, src/rondo/system/list_channels.c, the 00C5 version) ---- */
/* The list of VRAM lists a kind 1 channel plays: pairs of (frames to hold, VRAM list number), ended by $FF; $FE
   starts the channel over. */
const uint8_t *menu_channel_list(uint8_t list);
/* Where the list of copies a kind 3 channel steps starts, by the channel's list number: a place the channel keeps and menu_copy_step
   reads, the step it holds and the place of the one after it. */
uint16_t menu_copy_list_start(uint8_t list);
CopyStep menu_copy_step(uint16_t place, unsigned map_columns);

/* ---- the glyph objects' tables (the scene's third read, its last bank: GlyphRevealNext and its neighbours,
   src/rondo/menu/glyph_reveal.c, file_select.c) ---- */
/* The string a glyph object draws, by its string number: the place byte, then Shift-JIS codes as pairs of bytes (the
   first byte high), ended by a pair whose first byte is 0. */
const uint8_t *menu_glyph_string(uint8_t index);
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
