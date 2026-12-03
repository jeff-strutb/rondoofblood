/*
 * menu_internal.h: what the files of menu/ share with each other and with nobody else.
 */
#ifndef RONDO_MENU_INTERNAL_H
#define RONDO_MENU_INTERNAL_H

#include <stdint.h>

#include "system/wait.h"
#include "object/object.h"
#include "video/video.h"


/* ---- the file menu's cursor objects (file_cursor.c, name_entry.c) ---- */

/* A cursor object's own state: the cursor value (on the name page, the grid column), whether it is on its way (CURSOR_MOVING),
   the place it is sent to (X, Y) and the name page's grid row. */
typedef OBJECT_OWN_VIEW {
    uint8_t value;
    uint8_t on_its_way;
    uint8_t target_x;
    uint8_t target_y;
    uint8_t row;
} MenuCursor;
OBJECT_OWN_FITS(MenuCursor);
#define CURSOR_VALUE(o) (OBJECT_OWN(MenuCursor, o)->value)
#define CURSOR_ROW(o) (OBJECT_OWN(MenuCursor, o)->row)
#define CURSOR_TARGET_X(o) (OBJECT_OWN(MenuCursor, o)->target_x)
#define CURSOR_TARGET_Y(o) (OBJECT_OWN(MenuCursor, o)->target_y)
#define CURSOR_ON_ITS_WAY(o) (OBJECT_OWN(MenuCursor, o)->on_its_way)
#define CURSOR_MOVING 1u

/* ---- the scene objects (scene_objects.c, object.c) ---- */

/* A scene object's own state. The frames it counts (its slide, hold or wait; the record names it the life timer). The character
   page's objects (file_menu.c, file_pages.c): the character picture's start argument as last shown, and the flash beside it (0 at
   rest, 2 to start its list afresh, 1 to go on). The glyph objects (scene object kind 1, glyph_objects.c), which the title's
   script places (attract.c, ending.c, cutscene.c): the string it writes, the wait before its glide (two counters: the fine one
   runs through zero for each count of the coarse one), and the count of glyphs written and then of the glide's steps. */
typedef OBJECT_OWN_VIEW {
    union {
        uint8_t timer;
        uint8_t portrait_shown;
        uint8_t flash_state;
        uint8_t glyph_string;
    };
    uint8_t glyph_wait_fine;
    uint8_t glyph_wait_coarse;
    uint8_t glyph_count;
} SceneObjectOwn;
OBJECT_OWN_FITS(SceneObjectOwn);
#define SCENE_OWN(o) OBJECT_OWN(SceneObjectOwn, o)
#define PORTRAIT_SHOWN(o) (SCENE_OWN(o)->portrait_shown)
#define FLASH_STATE(o) (SCENE_OWN(o)->flash_state)
#define SCENE_TIMER(o) (SCENE_OWN(o)->timer)
#define GLYPH_STRING(o) (SCENE_OWN(o)->glyph_string)
#define GLYPH_WAIT_LOW(o) (SCENE_OWN(o)->glyph_wait_fine)
#define GLYPH_WAIT_HIGH(o) (SCENE_OWN(o)->glyph_wait_coarse)
#define GLYPH_COUNT(o) (SCENE_OWN(o)->glyph_count)

/* @routine 00C2:6DE ObjectFrameList: StepObjectFrames along the scene's list number `list`. */
FrameStep object_frame_list(unsigned object, unsigned list);

/* @routine 00DD:000 GlyphObjectByState: one step of a glyph object (glyph_objects.c). */
void glyph_object_step(unsigned object);

/* One frame of every scene object that has a kind (StepSceneObjects, @routine 00C2:16B). */
void scene_objects_step(void);

/* The 512 colours the palette effect of kind 6 keeps (effects.c); 512 words. */
uint16_t *effect_saved_colours(void);

/* A scene script's command 15 (the cutscenes' and the ending's): the 64 KB of ADPCM memory into the RAM banks (cutscene.c). */
void menu_load_banks_from_adpcm(void);

/* A routine of the front end that is not converted yet: names itself once on stderr and does nothing. */
void menu_unconverted(const char *what);


#endif
