/*
 * overlay_tables.h: the tables the palette effects and the list channels read, as one set the caller chooses: the title's
 * (data/menu_tables.h) or another overlay's, whose bank holds the same code with its own tables (the ending's:
 * data/ending_tables.h). A reader a set does not have is 0: the effect or the channel kind that needs it says so and gives up.
 */
#ifndef RONDO_OVERLAY_TABLES_H
#define RONDO_OVERLAY_TABLES_H

#include <stdint.h>

#include "system/wait.h"

typedef struct OverlayTables {
    const uint8_t *(*effect_list)(uint8_t list);        /* kind 1's list of packed palettes */
    const uint8_t *(*effect_fade_list)(uint8_t list);   /* kind 2's */
    const uint8_t *(*effect_shade_list)(uint8_t list);  /* kind 3's */
    const uint8_t *(*effect_colour)(uint8_t list);      /* kind 4's four bytes */
    const uint8_t *(*effect_blocks)(unsigned pointer);  /* the packed palette's blocks, and a copy list's bytes */
    uint16_t (*flash_colour)(unsigned index);           /* kind 5's */
    const uint8_t *(*flash_palettes)(void);
    const uint8_t *(*channel_list)(uint8_t list);       /* a kind 1 channel's list */
    unsigned (*copy_list_address)(uint8_t list);        /* a kind 3 channel's list of copies */
    const uint8_t *(*vram_list)(uint8_t number);        /* a video-memory list by number */
} OverlayTables;

/* The title overlay's set. */
extern const OverlayTables title_overlay_tables;

/* @routine 00C5:003 VecEffectStep00C5 and @routine 00C5:000 VecRunListChannels00C5 with another overlay's tables. */
WaitRun effects_run(const OverlayTables *tables);
WaitRun list_channels_run(const OverlayTables *tables);

#endif
