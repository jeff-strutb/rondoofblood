/*
 * stage10_g1.h: stage 10's object kinds $23, $24, $25, $27, $28, $2C, $2D and $2E (the objects' overlay at sector 1019, the table at
 * $AB77). The dispatch in stage10.c names them.
 */
#ifndef RONDO_OBJECT_STAGE10_G1_H
#define RONDO_OBJECT_STAGE10_G1_H

void stage10_kind_23(unsigned slot);
void stage10_kind_24(unsigned slot);
void stage10_kind_25(unsigned slot);
void stage10_kind_27(unsigned slot);
void stage10_kind_28(unsigned slot);
void stage10_kind_2c(unsigned slot);
void stage10_kind_2d(unsigned slot);
void stage10_kind_2e(unsigned slot);

#endif
