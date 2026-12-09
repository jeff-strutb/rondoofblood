/*
 * chain.h: the chain, a head that drags nine links behind it (object/chain.c): stage 7's (kinds $40 and $41) and stage 8's (kinds
 * $22 and $23) are the same code with their own tables and these few differences.
 */
#ifndef RONDO_OBJECT_CHAIN_H
#define RONDO_OBJECT_CHAIN_H

#include <stdint.h>

#include "data/object_tables.h"
#include "system/state.h"

#include "object/chain_h_own.h"   /* its own state's view: ChainShot */

typedef struct ChainLook {
    ObjectTablesStage tables;              /* whose tables (data/chain_tables.h) */
    uint8_t angle_offset;               /* the angle at rest: the trail's fill, and the turn from the head's angle to its heading */
    uint8_t link_kind;                  /* the kind of its nine links */
    uint8_t shot_kind;                  /* what it starts in its third state */
    uint8_t beaten_sound;               /* the sound when beaten; 0 none */
    uint8_t lash_sound;                 /* the sound when it aims its links at the player */
    uint8_t collapsed_frame;            /* its frame once beaten */
    uint8_t link_hitbox;                /* a link's hit box set after its record; 0 as the record gives it */
    uint8_t head_kind;                  /* stage 8's: its shot becomes a piece unless its head is this kind and not beaten; 0 none */
} ChainLook;

void chain_head(unsigned slot, const ChainLook *look);
void chain_link(unsigned slot, const ChainLook *look);
void chain_shot(unsigned slot, const ChainLook *look);

#endif
