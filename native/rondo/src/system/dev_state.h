/*
 * dev_state.h: save states and the invincibility switch, a development aid for testing (system/dev_state.c). Not part of
 * the game.
 *
 * Key 1 saves the whole game state to a file: every static the game keeps, by name (file, function, name), so a state taken
 * on one build loads on a later one; a pointer is kept as the named place it points into. RONDO_STATE=FILE loads one as the
 * first update begins. The engine's resources (the picture's tiles, map and colours, the PSG, the sample voice, the CD
 * track) are not state: they are sent again from the loaded state.
 *
 * Key 9 turns the player's invincibility on and off: while on, the hit the player was given is taken away before each
 * frame's logic, so no hit lands (no damage, no knock-back). The original's player (tools/rondo/pceplay) does the same at the
 * same point, FrameInterrupt's full frame (69:41A1), so the two still run alike. Falling off the map still kills.
 *
 * Each static the state holds is named once, by a line after its definition:
 *   STATE_KEEP(name)            a static at file scope
 *   STATE_KEEP_LOCAL(name)      a static inside a function
 *   STATE_KEEP_POINTER(name)    a pointer at file scope (kept as the place it points into)
 *   STATE_TARGET(name)          a constant a kept pointer may point into
 */
#ifndef RONDO_DEV_STATE_H
#define RONDO_DEV_STATE_H

#include <stdint.h>

#include "npce/npce.h"

typedef struct StateEntry {
    const char *file;                   /* __FILE__ */
    const char *function;               /* "" at file scope */
    const char *name;
    union {
        void *data;                     /* STATE_PLAIN and STATE_POINTER: the kept variable, written when a state is taken */
        const void *target;             /* STATE_PLACE: a constant a kept pointer may point into, only read */
    } at;
    uint64_t bytes;
    uint64_t kind;                      /* STATE_PLAIN, STATE_POINTER or STATE_PLACE */
} StateEntry;

enum { STATE_PLAIN, STATE_POINTER, STATE_PLACE };

#if defined(RONDO_DEV) && defined(__APPLE__)
#define STATE_SECTION __attribute__((used, section("__DATA,rondo_state,regular,no_dead_strip"), aligned(8)))
#elif defined(RONDO_DEV) && defined(__ELF__)
#if defined(__has_attribute) && __has_attribute(retain)
#define STATE_SECTION __attribute__((used, retain, section("rondo_state"), aligned(8)))
#else
#define STATE_SECTION __attribute__((used, section("rondo_state"), aligned(8)))
#endif
#endif

#ifdef STATE_SECTION
#define STATE_ENTRY(v, function, member, kind) \
    static const StateEntry state_entry_##v STATE_SECTION = { __FILE__, function, #v, { .member = &(v) }, sizeof(v), kind }
#define STATE_KEEP(v) STATE_ENTRY(v, "", data, STATE_PLAIN)
#define STATE_KEEP_LOCAL(v) STATE_ENTRY(v, __func__, data, STATE_PLAIN)
#define STATE_KEEP_POINTER(v) STATE_ENTRY(v, "", data, STATE_POINTER)
#define STATE_TARGET(v) STATE_ENTRY(v, "", target, STATE_PLACE)
#else                                   /* a build without RONDO_DEV, or no section to gather them in: save states are off */
#define STATE_KEEP(v) typedef int state_entry_##v
#define STATE_KEEP_LOCAL(v) (void)0
#define STATE_KEEP_POINTER(v) typedef int state_entry_##v
#define STATE_TARGET(v) typedef int state_entry_##v
#endif

/* As each update begins: key 9's switch, key 1's save, a save's file written once the audio thread has given its part, and
   RONDO_STATE's load at the first update. */
#ifdef RONDO_DEV
void dev_state_update(const npce_input *input);
#else
static inline void dev_state_update(const npce_input *input) { (void)input; }
#endif

#endif
