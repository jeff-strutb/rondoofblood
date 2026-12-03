/*
 * stage12s.h: zStage 12's secret route's object kinds (the overlay at sector 13F9, its table at $ABAF), one function for
 * each handler the table names that the stage owns. stage12s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE12S_H
#define RONDO_OBJECT_STAGE12S_H

#include "object/object.h"

/* The boss's own state (kind $3C in slot $10); the twins read its roar's pick. */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* place 0: counts every frame */
    uint8_t wait;                       /* place 1 */
    uint8_t near_count;                 /* place 2: frames the player has stayed near */
    uint8_t pace_wait;                  /* place 3: pacing frames before it roars */
    uint8_t roars;                      /* place 4: roars made */
    uint8_t roar;                       /* place 5: this roar's pick (1 to 3), 0 when not roaring */
    uint8_t direction;                  /* place 6: its pace's direction */
    uint8_t hop;                        /* place 7: 1 when it hops rather than leaps */
    uint8_t wary;                       /* place 8: 1 while a strike or the player's nearness sends it leaping */
    uint8_t quiet;                      /* place 9: 1 once dissolving: its frames cue nothing */
    uint8_t dissolve;                   /* place 10: its dissolve's step (0 to $3F) */
} Stage12sBoss;
OBJECT_OWN_FITS(Stage12sBoss);

/* The twins' core's own state (kind $42 in slot $13); the twins orbit it by its phase at its size. */
typedef OBJECT_OWN_VIEW {
    uint16_t count;                     /* places 0 (high) and 1 (low) */
    uint8_t phase;                      /* place 2: its glow's phase */
    uint16_t size;                      /* places 3 (high) and 4 (low): 8.8 */
    uint8_t unused_5;
    uint8_t angle;                      /* place 6 */
    uint8_t swell;                      /* place 7: its size's swell, by the sine */
} Stage12sCore;
OBJECT_OWN_FITS(Stage12sCore);

/* stage12s_twins.c */
void stage12s_kind_3f(unsigned slot);
void stage12s_kind_40(unsigned slot);

/* stage12s_boss.c */
void stage12s_kind_3c(unsigned slot);

/* stage12s_kinds.c */
void stage12s_kind_21(unsigned slot);
void stage12s_kind_22(unsigned slot);
void stage12s_kind_24(unsigned slot);
void stage12s_kind_3d(unsigned slot);
void stage12s_kind_3e(unsigned slot);
void stage12s_kind_41(unsigned slot);
void stage12s_kind_42(unsigned slot);

#endif
