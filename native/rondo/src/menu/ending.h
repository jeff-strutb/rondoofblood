/*
 * ending.h: the ending (game mode 10), the code the record keeps in menu/ending.c: a script engine of its own (the cutscene
 * engine's commands, cutscene.c, with its own tables, its own fifth command and no sixteenth) and the state machines of the
 * scene's objects. The overlay is scene 7's first read (data/ending_tables.h); the mode handler reaches it through the
 * overlay's entry 0 (system/overlay.h).
 *
 * ending.c        the script engine, the overlay and its entry
 * ending_objects.c the objects that scroll the screen, split it in bands and play lists, and the kind dispatch
 * ending_credits.c the objects that rise, fall, fly and scatter, and the credits' scroll
 * ending_effects.c the palette effects of the ending's bank
 */
#ifndef RONDO_ENDING_H
#define RONDO_ENDING_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object.h"
#include "system/overlay.h"
#include "system/wait.h"

/* The overlay of the ending's scene (scene 7: the first of the three scenes the screens' load reads); NULL for any other. */
const Overlay *ending_overlay(uint8_t scene);

/* @routine 010D:000 EndingStep (entry 0): one call of the ending's mode. */
WaitRun ending_step(void);

/* The two calls the frame makes before the mode (system/overlay.h per_frame): the palette effects' step (@routine 0111:003
   EndingEffectEntry, ending_effects.c) and the list channels' run. */
WaitRun ending_effects_frame(void);
WaitRun ending_list_channels_frame(void);

/* ---- the objects ---- */
/* @routine 010D:1E9 EndingDispatchKind: one object's step for its kind (kinds 2 to $20; kind 1 has no code). */
void ending_object_step(unsigned kind, unsigned object);

/* What the object files share. */
/* @routine 010D:5F3 EndingHoldTimer: counts the object's hold down; true while it has not run out (the handler returns). */
bool ending_hold_running(unsigned object);
/* @routine 010E:1F6 EndingFrameList: the object's animation stepped along the ending's list `list`. */
FrameStep ending_play_list(unsigned object, unsigned list);
/* The raster effect $13 and the Y low bytes of the scroll's two pairs of bands (slots 1 and 5 `first`, 2 and 6 `second`). */
void ending_raster_bands(uint8_t first, uint8_t second);

/* ending_credits.c */
void ending_wait_for_list(unsigned object);
void ending_fly_off(unsigned object);
void ending_drop_and_bounce(unsigned object);
void ending_rise_to_y40(unsigned object);
void ending_rise_frame_31(unsigned object);
void ending_rise_frame_32a(unsigned object);
void ending_rise_frame_32b(unsigned object);
void ending_rise_with_list(unsigned object);
void ending_aim_at_place(unsigned object);
void ending_credit_scroll_start(unsigned object);
void ending_falling_piece(unsigned object);
void ending_piece_spawn(unsigned object);

#endif
