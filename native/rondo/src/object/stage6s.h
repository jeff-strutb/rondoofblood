/*
 * stage6s.h: zStage 6's secret route's object kinds (the overlay at sector 0B49, its table at $AA35), one function for
 * each handler the table names that the stage owns. stage6s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE6S_H
#define RONDO_OBJECT_STAGE6S_H

#include "object/object.h"
#include "object/object_own.h"

/* Kind $24, the secret route's boss (slot $10): its own state, which its hitbox follower (kind $26) reads. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t count;
    uint8_t walk_dir;
    uint8_t walks;                      /* walks made: picks the next walk's length */
    uint8_t frames;                     /* counts every frame */
    uint8_t shows_hitbox;               /* 0 while its hitbox does not show: its frames start lists, and its hitbox follower shows */
    uint8_t wake_step;
    uint8_t struck;                     /* times struck (and, dying, its bounces) */
} Stage6sBoss;
OBJECT_OWN_FITS(Stage6sBoss);

/* Kind $27, a leaper the boss's slam sends: its number, 0 to 4, which picks its speeds. */
typedef OBJECT_OWN_VIEW { uint8_t number; } Stage6sLeaper;
OBJECT_OWN_FITS(Stage6sLeaper);

static inline uint8_t stage6s_boss_shows_hitbox(void)
{
    return OBJECT_OWN(Stage6sBoss, &g.objects[0x10])->shows_hitbox;
}

/* stage6s_boss.c */
void stage6s_kind_24(unsigned slot);
/* stage6s_kinds.c */
void stage6s_send_scatter(unsigned slot);
void stage6s_debris_spurt(unsigned slot, uint8_t count);
void stage6s_kind_23(unsigned slot);
void stage6s_kind_25(unsigned slot);
void stage6s_kind_26(unsigned slot);
void stage6s_kind_27(unsigned slot);
void stage6s_kind_28(unsigned slot);
void stage6s_kind_29(unsigned slot);
void stage6s_kind_2a(unsigned slot);
void stage6s_kind_2b(unsigned slot);
void stage6s_kind_2c(unsigned slot);
void stage6s_kind_2d(unsigned slot);
void stage6s_kind_2e(unsigned slot);
void stage6s_kind_30(unsigned slot);
void stage6s_kind_31(unsigned slot);

/* A state or substate past its table: prints the routine, the value and the table's entry count to stderr and exits. */
void stage6s_past_the_table(const char *routine, unsigned value, unsigned limit);

#endif
