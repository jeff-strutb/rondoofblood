/*
 * stage4s.h: zStage 4's secret route's object kinds (the overlay at sector 0889, its table at $AA35), one function for
 * each handler the table names that the stage owns. stage4s.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE4S_H
#define RONDO_OBJECT_STAGE4S_H

#include "object/object.h"
#include "object/object_own.h"

/* The boss's echoes (kind $26) in slots $12 to $15: their mode (the boss sets it) and their number. */
#define STAGE4S_ECHO_FIRST 0x12u
#define STAGE4S_ECHO_END 0x16u
enum { STAGE4S_ECHO_HIDDEN, STAGE4S_ECHO_COPY, STAGE4S_ECHO_SHADOW };
typedef OBJECT_OWN_VIEW {
    uint8_t mode;
    uint8_t n;
} Stage4sEcho;
OBJECT_OWN_FITS(Stage4sEcho);

/* stage4s_boss.c */
void stage4s_kind_20(unsigned slot);
/* stage4s_kinds.c */
void stage4s_kind_21(unsigned slot);
void stage4s_kind_22(unsigned slot);
void stage4s_kind_23(unsigned slot);
void stage4s_kind_24(unsigned slot);
void stage4s_kind_25(unsigned slot);
void stage4s_kind_26(unsigned slot);
void stage4s_kind_27(unsigned slot);
void stage4s_kind_28(unsigned slot);
void stage4s_kind_29(unsigned slot);
void stage4s_kind_2b(unsigned slot);
void stage4s_kind_2c(unsigned slot);
void stage4s_kind_2f(unsigned slot);

#endif
