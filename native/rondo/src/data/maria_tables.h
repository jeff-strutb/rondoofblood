/*
 * maria_tables.h: Maria's tables, as typed readers.
 *
 * Maria's code and data are an overlay of 16 KB (eight sectors) that the original loaded with scene 1 (the second
 * character's scene) and ran at $A000 to $DFFF, as Richter's lies there for scene 0. Where each table lies in it is
 * written once, in maria_tables.c.
 */
#ifndef RONDO_MARIA_TABLES_H
#define RONDO_MARIA_TABLES_H

#include <stdint.h>

/* For the readers of other data/ files, and for the tables a worker reads by its run address: Maria's overlay's 16 KB as the
   original ran it, and the address it ran its first byte at ($A000). A table lies at its run address less `*base`. */
const uint8_t *maria_overlay_image(unsigned *base);

/* The tables of Maria's overlay; the enum grows in maria_tables.c's order. An element is a byte or a 16-bit word (low byte
   first); an index counts elements. */
typedef enum MariaTable {
    /* bytes */
    MT_BYTE_TABLES,
    /* words */
    MT_WORD_TABLES = 0x100
} MariaTable;

uint8_t maria_table8(MariaTable table, unsigned index);
uint16_t maria_table16(MariaTable table, unsigned index);

/* The list of animation `animation` of Maria's overlay (pairs of frames and frame; $FF stops it, $FE starts it over).
   Valid until the next call. */
const uint8_t *maria_animation_list(unsigned animation);

#endif
