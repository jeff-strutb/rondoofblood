/*
 * stage12_more.h: stage 12's remaining own kinds (the objects' overlay at sector 12D9; its table at $ABAF), one function for each
 * handler the table names that stage12_kinds.c and stage12_flyers.c do not hold. Kind $24 (the room's door, JumpByStateTable12DA71E)
 * is the secret route's kind $24 byte for byte but for its table, so it is stage12s_kind_24 (object/stage12s.h).
 *
 * The dispatch (stage12.c) sends:
 *   $23  $B120  JumpByStateTable12DB120   stage12_kind_23   the arena's start: holds the player, throws the kind that waits
 *   $25  $B2AC  JumpByStateTable12DB2AC   stage12_kind_25   the thrower that spirals in and tosses pieces
 *   $27  $AF93  JumpByStateTable12DA793   stage12_kind_27   the boss rush's sequencer
 *   $28  $B418  CheckedJump12DB418        stage12_kind_28   the first boss (stage12_boss.c)
 *   $2A  $B8C8  CheckedJump12DC0C8        stage12_kind_2a   the debris its death spreads (stage12_boss.c)
 *   $2C  $BA1F  LeadTrail12DC             stage12_kind_2c   the lead boss (stage12_lead.c)
 *   $2D  $C037  StateWhileOwner12DD       stage12_kind_2d   the lead's eight streamers (stage12_lead.c)
 *   $2F  $C199  JumpByStateTable12DD199   stage12_kind_2f   the lead's spit (stage12_lead.c)
 *   $31  $C358  CheckedJump12DD358        stage12_kind_31   the walking boss with the arms (stage12_walker.c)
 *   $34  $C74C  CarryThenByState12DD      stage12_kind_34   the platforms that rise and carry the player (stage12_more.c)
 *   $35  $C878  AnimateByWorkDThenState12DE stage12_kind_35 the spinning shots (stage12_more.c)
 *   $37  $CA4C  CheckedJump12DE24C        stage12_kind_37   the second walking boss (stage12_walker.c)
 */
#ifndef RONDO_OBJECT_STAGE12_MORE_H
#define RONDO_OBJECT_STAGE12_MORE_H

#include <stdio.h>
#include <stdlib.h>

#include "data/video_tables.h"
#include "object/object.h"

/* A state or substate past the last entry of the routine's jump table (the original runs the bytes after the table): the run stops. */
static inline void stage12_stop_unhandled(const char *routine, const char *what, unsigned value, unsigned last)
{
    fprintf(stderr, "rondo: %s: %s %u has no handler (the table has entries up to %u)\n", routine, what, value, last);
    exit(1);
}

/* stage12_more.c */
void stage12_kind_23(unsigned slot);
void stage12_kind_25(unsigned slot);
void stage12_kind_27(unsigned slot);
void stage12_kind_34(unsigned slot);
void stage12_kind_35(unsigned slot);

/* stage12_boss.c */
void stage12_kind_28(unsigned slot);
void stage12_kind_2a(unsigned slot);

/* stage12_lead.c */
void stage12_kind_2c(unsigned slot);
void stage12_kind_2d(unsigned slot);
void stage12_kind_2f(unsigned slot);

/* stage12_walker.c */
void stage12_kind_31(unsigned slot);
void stage12_kind_37(unsigned slot);

/* stage12_dissolve.c: @routine 12DA:33A DissolveMask12DA33A and 12DA:365 DissolveWords12DA365. One dissolve step: of every pattern
   from `first` up to `end` (less one) that `word_of` names, every fourth word from the row the step's high bits name loses the bit
   its low bits name. */
typedef TileWord (*Stage12PatternWord)(unsigned pattern, unsigned word);
#define STAGE12_PATTERN_WORDS 64u
void stage12_dissolve_step(Stage12PatternWord word_of, unsigned first, unsigned end, uint8_t step);

#endif
