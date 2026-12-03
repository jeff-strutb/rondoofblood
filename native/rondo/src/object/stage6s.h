/*
 * stage6s.h: zStage 6's secret route's object kinds (the overlay at sector 0B49, its table at $AA35), one function for
 * each handler the table names that the stage owns. stage6s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE6S_H
#define RONDO_OBJECT_STAGE6S_H

#include "object/object.h"
#include "object/object_own.h"

/* The boss's (kind $24, slot $10) own place 5, which its hitbox follower (kind $26) reads: 0 while its hitbox does not show. The
   boss's own view keeps this field at place 5. */
typedef OBJECT_OWN_VIEW {
    uint8_t unread[5];
    uint8_t shows_hitbox;
} Stage6sBossShared;
OBJECT_OWN_FITS(Stage6sBossShared);

static inline uint8_t stage6s_boss_shows_hitbox(void)
{
    return OBJECT_OWN(Stage6sBossShared, &g.objects[0x10])->shows_hitbox;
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

#endif
