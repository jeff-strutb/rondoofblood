/*
 * stage14s.h: zStage 14's secret route's object kinds (the overlay at sector 16C9, its table at $AB0D), one function for
 * each handler the table names that the stage owns. stage14s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE14S_H
#define RONDO_OBJECT_STAGE14S_H

#include "object/object.h"

/* The boss's own state (kind $21 in slot $10); its head helper (kind $23) counts itself in at place 8. */
#define STAGE14S_BOSS_SLOT 0x10u
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 */
    uint8_t angle;                      /* place 1: its heading (and its sway's while it floats down) */
    uint16_t speed;                     /* places 2 (high) and 3 (low): 8.8 */
    uint8_t point;                      /* place 4: the point it flies to; counts its calls */
    uint8_t unused_5;
    uint8_t frames;                     /* place 6: counts every frame */
    uint8_t patience;                   /* place 7: flying frames before it calls */
    uint8_t heads;                      /* place 8: heads (kind $23) started: their low bit picks the head's attack */
    uint8_t smoke;                      /* place 9: frames it smokes after a strike */
    uint8_t dissolve;                   /* place 10: its dissolve's step (0 to $3F) */
    uint8_t shot_wait;                  /* place 11: frames to its next shot */
} Stage14sBoss;
OBJECT_OWN_FITS(Stage14sBoss);

/* An arm's own state: its segments (kind $24 in slots $11 to $15) and hands (kind $25 in slots $17 and $18); the head (kind $23)
   swings the segments by their angle; a hand (and the first segment) holds the player with places 10 to 12. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0: a segment's swing */
    uint8_t wait;                       /* place 1 */
    uint8_t unused_2_to_9[8];
    uint8_t holding;                    /* place 10: 1 while it holds the player */
    uint8_t pull_x;                     /* place 11: its pull's X speed's high byte on him, easing to 0 */
    uint8_t pull_y;                     /* place 12: and Y */
} Stage14sArm;
OBJECT_OWN_FITS(Stage14sArm);

/* stage14s_boss.c */
void stage14s_kind_21(unsigned slot);

/* stage14s_kinds.c */
void stage14s_kind_22(unsigned slot);
void stage14s_kind_23(unsigned slot);
void stage14s_kind_24(unsigned slot);
void stage14s_kind_25(unsigned slot);
void stage14s_kind_26(unsigned slot);
void stage14s_kind_27(unsigned slot);
void stage14s_kind_28(unsigned slot);
void stage14s_kind_2b(unsigned slot);
void stage14s_kind_2c(unsigned slot);

#endif
