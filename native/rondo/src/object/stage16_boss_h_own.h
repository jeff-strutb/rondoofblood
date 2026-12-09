/*
 * stage16_boss_h_own.h: the own-state view of object/stage16_boss.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE16_BOSS_H_OWN_H
#define RONDO_OBJECT_STAGE16_BOSS_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The boss's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* place 0: counted every frame (an even count lets it send a seeker while it hops) */
    uint8_t wait;                       /* place 1: frames before its next step */
    uint8_t cycle;                      /* place 2: counts its turns (the original reads its low four bits: CYCLE_MASK in stage16_boss.c) */
    uint8_t swing;                      /* place 3: its bob's angle */
    uint8_t choices;                    /* place 4: counts its choices of what to do at the edge (the original reads its low three bits) */
    uint8_t rounds;                     /* place 5: its round of darts (kind $2C): the dart's start argument, and the count of rounds (three) */
    bool throwing;                      /* place 6: set while a glow (kind $27) it threw is out: its frames cue no list channel */
} Stage16Boss;
OBJECT_OWN_FITS(Stage16Boss);

#endif
