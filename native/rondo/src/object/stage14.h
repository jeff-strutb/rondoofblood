/*
 * stage14.h: zStage 14's object kinds, one function for each handler its table (the objects' overlay at sector 1619, the table at
 * $AB77) names that the stage owns. stage14.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE14_H
#define RONDO_OBJECT_STAGE14_H

#include <stdbool.h>

#include "object/object.h"

/* stage14_spawn.c */
void stage14_kind_2b(unsigned slot);
void stage14_kind_2c(unsigned slot);
void stage14_kind_2d(unsigned slot);
void stage14_kind_2e(unsigned slot);
void stage14_kind_2f(unsigned slot);
void stage14_kind_31(unsigned slot);
void stage14_kind_32(unsigned slot);
void stage14_kind_34(unsigned slot);

/* stage14_crawler.c */
void stage14_kind_35(unsigned slot);
void stage14_kind_36(unsigned slot);
void stage14_kind_37(unsigned slot);

/* stage14_walker.c */
void stage14_kind_47(unsigned slot);
void stage14_kind_48(unsigned slot);
void stage14_kind_49(unsigned slot);
void stage14_kind_51(unsigned slot);

/* stage14_boss.c */
void stage14_kind_4a(unsigned slot);
void stage14_kind_4b(unsigned slot);
void stage14_kind_4c(unsigned slot);
void stage14_kind_4d(unsigned slot);

/* stage14_blocks.c */
void stage14_kind_21(unsigned slot);
void stage14_kind_22(unsigned slot);
void stage14_kind_3f(unsigned slot);
void stage14_kind_40(unsigned slot);
void stage14_kind_42(unsigned slot);
void stage14_kind_45(unsigned slot);
void stage14_kind_4e(unsigned slot);
void stage14_kind_4f(unsigned slot);
void stage14_kind_53(unsigned slot);
void stage14_kind_55(unsigned slot);

/* stage14_stage.c */
void stage14_kind_24(unsigned slot);
void stage14_kind_27(unsigned slot);
void stage14_kind_28(unsigned slot);
void stage14_kind_29(unsigned slot);
void stage14_kind_2a(unsigned slot);
void stage14_kind_41(unsigned slot);
void stage14_kind_43(unsigned slot);
void stage14_kind_44(unsigned slot);
void stage14_kind_46(unsigned slot);
void stage14_kind_52(unsigned slot);
void stage14_kind_54(unsigned slot);

#endif
