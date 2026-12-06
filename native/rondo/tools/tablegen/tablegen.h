/*
 * tablegen.h: the table generator (build time, host only). It runs the original's loads with the extraction readers (read/, the
 * readers that take a table's values from the original's loaded bytes at the addresses its code read them at) and writes each
 * table as a typed C initializer into gen/, which the game compiles. The game itself never reads a bank, an address or a disc
 * place: only these readers do, and only here.
 *
 * A table is read in a context: the scenes a stage loads, for a stage's tables. Each is read twice, with the banks first filled
 * with two different values and with each character, and the two must agree byte for byte, so no table holds a byte that no load
 * wrote or that depends on the character, unless its generator says it does.
 */
#ifndef TABLEGEN_H
#define TABLEGEN_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* The banks as StageLoad leaves them for the stage (its index, secret or not) with the character: its three scenes loaded over
   banks all `fill`. */
void tg_load_stage(unsigned index, bool secret, unsigned character, uint8_t fill);
/* One scene's reads, bank mappings and tile copy over the banks as they are (LoadSceneScript without its VRAM calls): for a
   context that loads more after StageLoad (a section's scenes), after tg_load_stage. */
void tg_load_scene(unsigned scene);

/* The output: tg_begin opens gen/<name>.c (its first lines include `header`), tg_end closes it. Between them a generator prints
   with tg_print; the text is compared between the contexts (tg_context_*), and written once. */
void tg_print(const char *fmt, ...);
/* Ends with a message on stderr and exit status 1. */
void tg_fail(const char *fmt, ...);

/* One generator: `emit` prints the file's text in the context loaded; `load` loads that context with the character and fill
   given. */
typedef struct TgUnit {
    const char *name;                   /* gen/<name>.c */
    const char *header;                 /* the schema header it includes, as "data/....h" */
    void (*load)(unsigned character, uint8_t fill);
    void (*emit)(void);
    bool by_character;                  /* the text may differ by character: it is written for each, as two files */
} TgUnit;

/* Each generator file names its unit once, at file scope: TG_UNIT(tg_stage7, "stage7_data", "data/stage7_data.h", load, emit, false);
   the unit adds itself to the generator's list as the program starts, so no list is shared between generator files. */
void tg_register(const TgUnit *unit);
#define TG_UNIT(var, name, header, load, emit, by_character) \
    const TgUnit var = { name, header, load, emit, by_character }; \
    __attribute__((constructor)) static void var##_register(void) { tg_register(&var); }

/* ---- printing helpers ---- */
void tg_u8_array(const char *field, unsigned count, uint8_t (*at)(unsigned i));
void tg_i8_array(const char *field, unsigned count, int8_t (*at)(unsigned i));
void tg_u16_array(const char *field, unsigned count, uint16_t (*at)(unsigned i));
void tg_i16_array(const char *field, unsigned count, int16_t (*at)(unsigned i));

/* A frame list (pairs of frames to hold and a frame, a hold of 0 ending it), read from `bytes`, as a static array named `name`;
   its pairs to the end and the end. Fails when no end comes within the 128 pairs a list's step can reach. */
void tg_frame_list(const char *name, const uint8_t *bytes);
/* A frame list in the banks printed as its first `pairs` pairs only (to and past its end mark), for a list whose 128 pairs reach
   bytes its context does not hold alike (written by the character's scene, say): the unit proves in a comment that no step of
   `pairs` or more reaches it. */
void tg_frame_list_first(const char *name, const uint8_t *bytes, unsigned pairs);

/* A VRAM list (its entries as the extraction readers give them, NULL for none) decoded in the context loaded into the pieces
   src/data/vram_list.h holds: static VramPieces `name`_busy and `name`_idle (the idle flag's bit 0 clear and set; the second a
   #define of the first when they are the same), with their words. The including header must include data/vram_list.h. Fails
   on a source outside the banks, a read of bank 0 other than the kept video memory, or a list or stream with no end. */
void tg_vram_list(const char *name, const uint8_t *entries);
/* Forgets the words tg_vram_list has printed, which it prints once in a file and shares: a unit that prints VRAM lists calls it
   first in its emit. */
void tg_vram_reset(void);

#endif
