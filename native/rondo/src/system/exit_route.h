/*
 * exit_route.h: the way out a gate or a door asked for (g.exit_route), as a typed value. The original held it in one byte
 * (zField8C = $208C) that the stage code wrote and read in three ways:
 *   - a gate's or door's number: its start argument's low nibble plus 1 (1 to 16); the walk and the flash read it as a number
 *     (below 3, below 7, 9 and up, the two doors $0B and $0C, its low bit the side the walk goes);
 *   - the scroll has arrived: bit 7 set on top of the number (the walk's steps wait for it and clear it);
 *   - a section code: the doors of stages 9 and 14 take their start argument plus 1 (object/stage9_kinds.c, stage14_stage.c), whose high
 *     nibble is the section the walk goes to (5 or 7 their own, $A or $C with the other route: stage0e_objects_c.c:2155 "top four bits $C"
 *     in the reference) and whose low nibble plus 1 is the entrance; StageClearedWalkOut reads the section as (route - 1) >> 4.
 * So the number (low nibble plus 1, 1 to 16), the section code (high nibble, 0 to 15) and the arrived flag are three fields. The
 * original's bit 7 was the arrived flag AND the top bit of a section code $A or $C: those are one byte there, so a section of 8 or more
 * reads as arrived, and clearing the arrived flag takes 8 off such a section. The functions below keep exactly that, by field.
 */
#ifndef RONDO_EXIT_ROUTE_H
#define RONDO_EXIT_ROUTE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct ExitRoute {
    uint8_t number;                     /* the way out's number plus 1: 0 when none asked for; 1 to 16 from a start argument's low nibble */
    uint8_t section;                    /* the section code, 0 to 15: 0 for a plain number */
    bool arrived;                       /* the scroll has arrived (the original's bit 7) */
} ExitRoute;

#define EXIT_ROUTE_NONE ((ExitRoute){ 0, 0, false })

/* The number the original's byte had, for the comparisons the reference makes on it (private to the predicates below). */
static inline uint8_t exit_route_value_(ExitRoute r)
{
    unsigned value = (unsigned)r.section * 16u + r.number;

    if (r.arrived && r.section < 8)
        value += 128u;
    return (uint8_t)value;
}

/* A gate's or door's way out: the start argument's low nibble plus 1. */
static inline ExitRoute exit_route_door(uint8_t start_arg)
{
    return (ExitRoute){ (uint8_t)((start_arg & 0x0Fu) + 1u), 0, false };
}

/* A door of stages 9, 14 and 4's secret: its start argument plus 1, the argument's high nibble the section code. */
static inline ExitRoute exit_route_section_door(uint8_t start_arg)
{
    return (ExitRoute){ (uint8_t)((start_arg & 0x0Fu) + 1u), (uint8_t)(start_arg >> 4), false };
}

/* The way out with the arrived flag on top of the start argument (not plus 1). */
static inline ExitRoute exit_route_arrived_with(uint8_t start_arg)
{
    return (ExitRoute){ (uint8_t)(start_arg & 0x0Fu), (uint8_t)(start_arg >> 4), true };
}

/* The way out `number` (the value stored, 1 to 15) with the arrived flag. */
static inline ExitRoute exit_route_arrived_number(uint8_t number)
{
    return (ExitRoute){ number, 0, true };
}

static inline bool exit_route_asked(ExitRoute r)                    /* the byte is not 0 */
{
    return exit_route_value_(r) != 0;
}

static inline bool exit_route_has_number(ExitRoute r)               /* the byte's low seven bits are not 0 */
{
    return (exit_route_value_(r) & 0x7Fu) != 0;
}

static inline bool exit_route_arrived_test(ExitRoute r)             /* bit 7: the arrived flag, or a section code of 8 up */
{
    return r.arrived || r.section >= 8;
}

static inline void exit_route_arrive(ExitRoute *r)                  /* bit 7 set */
{
    r->arrived = true;
}

static inline void exit_route_arrived_clear(ExitRoute *r)           /* bit 7 cleared: from a section code of 8 up it takes the 8 off */
{
    r->arrived = false;
    if (r->section >= 8)
        r->section = (uint8_t)(r->section - 8u);
}

static inline void exit_route_number_up(ExitRoute *r)               /* the byte plus 1 */
{
    r->number++;
}

static inline bool exit_route_below(ExitRoute r, unsigned n)        /* the byte is less than n */
{
    return exit_route_value_(r) < n;
}

static inline bool exit_route_at_least(ExitRoute r, unsigned n)     /* the byte is n or more */
{
    return exit_route_value_(r) >= n;
}

static inline bool exit_route_is(ExitRoute r, unsigned n)           /* the byte is n */
{
    return exit_route_value_(r) == n;
}

static inline unsigned exit_route_side(ExitRoute r)                 /* (byte - 1) AND 1: the side the walk goes */
{
    return (unsigned)(exit_route_value_(r) - 1) & 1u;
}

static inline uint8_t exit_route_section_entry(ExitRoute r)         /* (byte - 1) >> 4: the section the walk out goes to */
{
    return (uint8_t)(((int)exit_route_value_(r) - 1) >> 4);
}

#endif
