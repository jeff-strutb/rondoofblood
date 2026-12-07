/*
 * effect_lists.h: the palette effects' lists as the game holds them, decoded at build time (tools/tablegen), for every overlay
 * whose effect step reads them: the stage's (system/stage_effects.c), the title's and the cutscenes' and the ending's
 * (menu/effects.c). One set of types for all of them: the formats are the same code's.
 *
 * The original's formats, for the record: kind 1's list is a hold byte, a rounds byte (bit 7: forever; else the rounds, low seven
 * bits), then entries of four bytes (a colour address, a pointer to packed blocks) until a byte $FF where an entry would start;
 * the blocks are a count less one, then nine bytes a block (a byte of ninth bits, top first, and eight colours' low bytes). Kind
 * 2's is a hold byte, then colour addresses of two bytes until $FF. Kind 3's is a hold byte, then entries of four bytes as kind
 * 1's until $FF. Kind 4's is four bytes: a colour address and a colour.
 */
#ifndef RONDO_EFFECT_LISTS_H
#define RONDO_EFFECT_LISTS_H

#include <stdbool.h>
#include <stdint.h>

/* A packed palette: `count` blocks of eight colours (nine-bit words, the ninth bit put back) from colour `first`. */
typedef struct PackedPalette {
    uint16_t first;                     /* the colour address as the entry holds it (the reader masks it to the 512 colours) */
    uint16_t blocks;                    /* the blocks: the count byte plus one, 1 to 256 */
    const uint16_t *colours;            /* blocks x 8 */
} PackedPalette;

/* Kind 1's list of packed palettes, one a step. */
typedef struct EffectPaletteList {
    uint8_t hold;
    bool forever;                       /* the rounds byte's bit 7: the list plays without end */
    uint8_t rounds;                     /* the rounds to play when it does not (the rounds byte's low seven bits) */
    uint8_t count;                      /* the entries before the end mark */
    const PackedPalette *palettes;
} EffectPaletteList;

/* Kind 2's list: the colour addresses whose palettes darken. */
typedef struct EffectFadeList {
    uint8_t hold;
    uint8_t count;
    const uint16_t *firsts;             /* as the list holds them (the reader masks) */
} EffectFadeList;

/* Kind 3's list: packed palettes that darken by a shrinking amount. */
typedef struct EffectShadeList {
    uint8_t hold;
    uint8_t count;
    const PackedPalette *palettes;
} EffectShadeList;

/* Kind 4's colour: one colour written. */
typedef struct EffectColour {
    uint16_t at;                        /* as held (the reader masks) */
    uint16_t colour;                    /* as held (the reader masks to nine bits) */
} EffectColour;

#endif
