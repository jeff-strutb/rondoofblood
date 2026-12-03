/*
 * stage16_boss.h: stage 16's boss (kind $24 in slot $10 of the objects' overlay at sector 18D9, handler $B153, the record's
 * ChannelByFrame18DB; run as its woken kind $A4 through the table's wrap past $7F). stage16.c's dispatch calls stage16_kind_24 for it.
 * Kinds $25 (its shields, slots $11 to $13) and $2F (its orbiters, slots $11 to $14) ride it: they read its place, facing, kind and
 * hit-testing only.
 */
#ifndef RONDO_OBJECT_STAGE16_BOSS_H
#define RONDO_OBJECT_STAGE16_BOSS_H

#include "object/object.h"

/* The boss's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* place 0: counted every frame (an even count lets it send a seeker while it hops) */
    uint8_t wait;                       /* place 1: frames before its next step */
    uint8_t cycle;                      /* place 2: counts its turns (its low four bits pick the next substate or state) */
    uint8_t swing;                      /* place 3: its bob's angle */
    uint8_t choices;                    /* place 4: counts its choices of what to do at the edge (the low three bits pick) */
    uint8_t rounds;                     /* place 5: its round of darts (kind $2C): the dart's start argument, and the count of rounds (three) */
    uint8_t throwing;                   /* place 6: 1 while a glow (kind $27) it threw is out: its frames cue no list channel */
} Stage16Boss;
OBJECT_OWN_FITS(Stage16Boss);

void stage16_kind_24(unsigned slot);

#endif
