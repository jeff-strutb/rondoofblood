/*
 * stage14s.h: stage 14's secret route's object kinds, one function for each handler the dispatch table names that the stage owns.
 * stage14s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE14S_H
#define RONDO_OBJECT_STAGE14S_H

#include "object/object.h"

/* The boss's own state (kind $21 in slot $10); its head helper (kind $23) counts itself in by turning `second_head` over. */
#define STAGE14S_BOSS_SLOT 0x10u
typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t angle;                      /* its heading (and its sway's while it floats down) */
    uint16_t speed;                     /* 8.8 */
    uint8_t point;                      /* the point it flies to; counts its calls */
    uint8_t frames;                     /* counts every frame */
    uint8_t patience;                   /* flying frames before it calls */
    uint8_t second_head;                /* 1 when the next head (kind $23) started is the second kind of attack: turned over by each head */
    uint8_t smoke;                      /* frames it smokes after a strike */
    uint8_t dissolve;                   /* its dissolve's step (0 to $3F) */
    uint8_t shot_wait;                  /* frames to its next shot */
} Stage14sBoss;
OBJECT_OWN_FITS(Stage14sBoss);

/* An arm's own state: its segments (kind $24 in slots $11 to $15) and hands (kind $25 in slots $17 and $18); the head (kind $23)
   swings the segments by their angle; a hand (and the first segment) holds the player. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* a segment's swing */
    uint8_t wait;
    uint8_t holding;                    /* 1 while it holds the player */
    int8_t pull_x;                      /* its pull's X speed on him in whole pixels, easing to 0 */
    int8_t pull_y;                      /* and Y */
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
