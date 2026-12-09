/*
 * menu_internal.h: what the files of menu/ share with each other and with nobody else.
 */
#ifndef RONDO_MENU_INTERNAL_H
#define RONDO_MENU_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "system/wait.h"
#include "object/object.h"
#include "system/state.h"
#include "video/video.h"

/* ---- the file menu's cursor objects (file_cursor.c, name_entry.c) ---- */

#include "menu/menu_internal_h_own.h"   /* its own state's views: MenuCursor, SceneObjectOwn */

#define CURSOR_VALUE(o) (OBJECT_OWN(MenuCursor, o)->value)
#define CURSOR_ROW(o) (OBJECT_OWN(MenuCursor, o)->row)
#define CURSOR_TARGET_X(o) (OBJECT_OWN(MenuCursor, o)->target_x)
#define CURSOR_TARGET_Y(o) (OBJECT_OWN(MenuCursor, o)->target_y)
#define CURSOR_ON_ITS_WAY(o) (OBJECT_OWN(MenuCursor, o)->on_its_way)
#define CURSOR_MOVING 1u

/* ---- the scene objects (scene_objects.c, object.c) ---- */

#define SCENE_OWN(o) OBJECT_OWN(SceneObjectOwn, o)
#define PORTRAIT_SHOWN(o) (SCENE_OWN(o)->portrait_shown)
#define FLASH_STATE(o) (SCENE_OWN(o)->flash_state)
#define LIST_HOLDS(o) (SCENE_OWN(o)->list_holds)
#define SCENE_TIMER(o) (SCENE_OWN(o)->timer)
#define GLYPH_STRING(o) (SCENE_OWN(o)->glyph_string)
#define GLYPH_WAIT(o) (SCENE_OWN(o)->glyph_wait)
#define GLYPH_COUNT(o) (SCENE_OWN(o)->glyph_count)

/* @routine 00C2:6DE ObjectFrameList: StepObjectFrames along the scene's list number `list`. */
FrameStep object_frame_list(unsigned object, unsigned list);

/* @routine 00DD:000 GlyphObjectByState: one step of a glyph object (glyph_objects.c). */
void glyph_object_step(unsigned object);

/* One frame of every scene object that has a kind (StepSceneObjects, @routine 00C2:16B). */
void scene_objects_step(void);

#endif
