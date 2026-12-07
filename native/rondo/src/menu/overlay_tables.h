/*
 * overlay_tables.h: the tables the palette effects and the list channels read, as one set the caller chooses: the title's
 * (data/menu_tables.h) or another overlay's, whose bank holds the same code with its own tables (the cutscenes': data/
 * scene_bank_tables.h; the ending's: data/ending_tables.h). A reader a set does not have is 0: the effect or the channel kind that
 * needs it stops the run with a message (menu_stop). Every table is typed (data/effect_lists.h, data/vram_list.h, data/menu_tables.h's lists of
 * copies); no set has a kind 1 list channel's list, as no overlay of the front end starts a kind 1 channel.
 */
#ifndef RONDO_OVERLAY_TABLES_H
#define RONDO_OVERLAY_TABLES_H

#include <stdint.h>

#include "data/effect_lists.h"
#include "data/menu_tables.h"
#include "data/vram_list.h"
#include "system/wait.h"

/* Kind 5's palettes: the colour addresses the flash writes its colour over (as the list holds them: the effect masks them). */
typedef struct OverlayFlashPalettes {
    const uint16_t *at;
    unsigned count;
} OverlayFlashPalettes;

typedef struct OverlayTables {
    const EffectPaletteList *(*effect_list)(uint8_t list);      /* kind 1's list of packed palettes */
    const EffectFadeList *(*effect_fade_list)(uint8_t list);    /* kind 2's */
    const EffectShadeList *(*effect_shade_list)(uint8_t list);  /* kind 3's */
    const EffectColour *(*effect_colour)(uint8_t list);         /* kind 4's colour */
    uint16_t (*flash_colour)(unsigned index);           /* kind 5's */
    OverlayFlashPalettes (*flash_palettes)(void);
    const OverlayCopyList *(*copy_list)(uint8_t list);  /* a kind 3 channel's list of copies */
    VramPieceList (*vram_list)(uint8_t number);         /* a video-memory list by number */
} OverlayTables;

/* The title overlay's set. */
extern const OverlayTables title_overlay_tables;

/* @routine 00C5:003 VecEffectStep00C5 and @routine 00C5:000 VecRunListChannels00C5 with another overlay's tables. */
WaitRun effects_run(const OverlayTables *tables);
WaitRun list_channels_run(const OverlayTables *tables);

#endif
