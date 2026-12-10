/*
 * system_lists_tables.h: the stage's palette-effect lists, video-memory lists, copy lists and section records, over the tables as the
 * game holds them (system_lists_data.h, written by tools/tablegen/gen_system_lists.c). The route is the stage in g.stage and the
 * character is the one whose scene is loaded (g.character_loaded). A number or an index the tables do not hold is one the game does
 * not give: the reader says so and stops.
 */
#ifndef RONDO_SYSTEM_LISTS_TABLES_H
#define RONDO_SYSTEM_LISTS_TABLES_H

#include <stdint.h>

#include "data/effect_lists.h"
#include "data/system_lists_data.h"
#include "data/video_tables.h"
#include "data/vram_list.h"

/* A scene was loaded: when it is one of the scenes that write the banks some video-memory lists read (the same writers as the tally's
   glyphs), the lists decode as that scene left them; any other scene leaves the choice as it was. */
void system_lists_scene_loaded(uint8_t scene);

/* The stage's lists by number (kinds 1, 2 and 4 of the script slots; kind 3's shade lists are started by no site). */
const EffectPaletteList *system_effect_list(uint8_t list);
const EffectFadeList *system_effect_fade_list(uint8_t list);
const EffectColour *system_effect_colour(uint8_t list);
/* The video-memory list a list channel of kind 2 runs. */
VramPieceList system_vram_list(uint8_t number);
/* Step `index` of the copy list `list` (a list channel of kind 3), `next` is
   index + 1. A step is the list's end, a restart (index 0 again), a hold, or a copy. */
CopyStep system_copy_step(uint8_t list, unsigned index);
#ifdef RONDO_DEV
/* The development aids' (system/dev_keyframe.c): the step of copy list `list` that the original's place `address` in it is (the original
   held a channel's place as the step's address). False when the list has no step there. */
bool system_copy_step_at(uint8_t list, uint16_t address, unsigned *index);
#endif

/* The section's records of the stage (g.stage's route given as the stage byte): the stage lists, the VRAM runs, and the entry. */
const StageListsRecord *system_lists_record(StageId stage, unsigned section);
const StageVramRunsRecord *system_vram_runs_record(StageId stage, unsigned section);
const StageEntryRecord *system_entry_record(StageId stage, unsigned entry);

#endif
