/*
 * scene_after.h: the cutscenes after a stage (scenes $58 and $59, scenes $5A and $5B): each overlay's one call of the scene,
 * and the object handlers the two overlays share, each given the scene whose tables it reads (data/scene_after_tables.h).
 */
#ifndef RONDO_SCENE_AFTER_H
#define RONDO_SCENE_AFTER_H

#include <stdint.h>

#include "data/scene_after_tables.h"
#include "menu/menu_internal.h"
#include "system/wait.h"

/* The objects' own state: a spawn cycle's step and the text object's line (the first place, where the frames a slide moves, a
   cycle waits or a sparkle waits are SCENE_TIMER); a frame-list object's list (and a list cycle's current list) or a spawn cycle's
   wait in frames; the spawn cycle's place in the cycle of slots; the text object's glyph written and wait. */
typedef OBJECT_OWN_VIEW {
    union {
        uint8_t cycle_step;
        uint8_t text_line;
    };
    union {
        uint8_t list;
        uint8_t cycle_wait;
    };
    uint8_t cycle_phase;
    uint8_t text_glyph;
    uint8_t text_wait;
} AfterObject;
OBJECT_OWN_FITS(AfterObject);
#define AFTER_LIST(o) (OBJECT_OWN(AfterObject, o)->list)
#define CYCLE_WAIT(o) (OBJECT_OWN(AfterObject, o)->cycle_wait)
#define CYCLE_PHASE(o) (OBJECT_OWN(AfterObject, o)->cycle_phase)
#define CYCLE_STEP(o) (OBJECT_OWN(AfterObject, o)->cycle_step)
#define TEXT_LINE(o) (OBJECT_OWN(AfterObject, o)->text_line)
#define TEXT_GLYPH(o) (OBJECT_OWN(AfterObject, o)->text_glyph)
#define TEXT_WAIT(o) (OBJECT_OWN(AfterObject, o)->text_wait)

/* Each overlay's one call of the scene (its entry 0). */
WaitRun scene_58_step(void);
WaitRun scene_5a_step(void);

/* ---- the handlers both overlays hold (scene_after_stage.c); `scene` is AFTER_58 or AFTER_5A ---- */
void after_play_list_once(unsigned scene, unsigned object);
void after_slide(unsigned scene, unsigned object);
void after_slide_then_list(unsigned scene, unsigned object);
void after_cycle_lists(unsigned object, unsigned delay, unsigned limit);
void after_shake(unsigned scene, unsigned object);
void after_spawn_cycle(unsigned scene, AfterCycle cycle, unsigned object);
void after_swing(unsigned object, const uint8_t lo[6], const uint8_t hi[6]);
void after_load_patterns(unsigned object);
void after_show_objects_and_clear(unsigned object);
void after_sparkles(unsigned scene, unsigned base, unsigned object);
void after_sparkle_fall(unsigned object);
void after_scroll_layers(unsigned scene, unsigned raster, unsigned end, unsigned object);

/* ---- the text object (scene_after_text.c): kind 1 of both overlays ---- */
void after_text_object(unsigned scene, unsigned object);

#endif
