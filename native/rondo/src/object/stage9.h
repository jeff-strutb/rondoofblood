/*
 * stage9.h: stage 9's object kinds, one function for each handler its table (the objects' overlay at sector 0EB9, the table at
 * $AB77) names that the stage owns. stage9.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE9_H
#define RONDO_OBJECT_STAGE9_H

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"

/* A state or substate past its jump table's last entry: the original reads the bytes after the table as an address, so the run stops
   with the routine, the value and the table's entry count. */
static inline void stage9_past_the_table(const char *routine, unsigned value, unsigned count)
{
    fprintf(stderr, "rondo: stage9: %s: %u is past the table's %u entries\n", routine, value, count);
    exit(1);
}

/* The bell (kind $22) rolls along the planks in slot $11; kinds $2E and $35 set its state and the barrels read its path. */
#define STAGE9_BELL_SLOT 0x11u
#define STAGE9_BELL_PATH_END 0x13u      /* its path index at the path's end */
typedef OBJECT_OWN_VIEW {
    uint8_t ridden;                     /* place 0 (work_d): a bit a frame, newest in bit 0, of whether the player rides it */
    uint8_t unused_1_to_3[3];
    uint8_t wave;                       /* place 4 (work_h): its wave's step */
    uint8_t path;                       /* place 5 (work_i): the plank it is on (0 to $13), the path's entry */
    uint8_t loops;                      /* place 6 (work_j): the times the path has looped back to screen 3 */
    uint8_t bounce;                     /* place 7 (work_k): set by kind $2E as it passes under it: it bounces up */
    uint8_t barrel_hold;                /* place 8 (work_l): counted down as barrels roll; $30 set by the chain's shatter */
} Stage9Bell;
OBJECT_OWN_FITS(Stage9Bell);
static inline Stage9Bell *stage9_bell(void) { return OBJECT_OWN(Stage9Bell, &g.objects[STAGE9_BELL_SLOT]); }

/* Slot $13: the bell throws a kind $2F into it, or hangs a bell from its rope there (kind $AA, which runs kind $2A's handler). */
#define STAGE9_BARREL_SLOT 0x13u
/* The hanging bell (kinds $2A and $AA): the rolling bell sets its place on the rope as it starts; kind $2E makes it bounce. */
typedef OBJECT_OWN_VIEW {
    uint8_t rope_offset;                /* place 0 (work_d): its place along the rope from the rolling bell, signed across */
    uint8_t swing;                      /* place 1 (work_e): its swing's angle */
    uint8_t unused_2_3[2];
    uint8_t wave;                       /* place 4 (work_h): its wave's step */
    uint8_t unused_5_6[2];
    uint8_t bounce;                     /* place 7 (work_k): set by kind $2E as it passes it: it bounces up */
    uint32_t drop : 24;                 /* places 8 to 10 (work_l the fraction, work_m, work_n): its Y from the rope while it bounces, 16.8 */
    uint8_t ridden;                     /* place 11 (work_o): a bit a frame, newest in bit 0, of whether the player stands on it */
} Stage9HangingBell;
OBJECT_OWN_FITS(Stage9HangingBell);
#define STAGE9_HANGING_START 0x80       /* its place on the rope as the rolling bell starts it */

/* stage9_rafts.c: what the bell shares with the rafts */
/* @routine 0EBC:0DE PushOnWhenHit0EBC: whether the player stands on it (its block $20 by $16), his push set or cleared to say so. */
bool stage9_push_on_when_hit(unsigned slot);
/* @routine 0EBC:12C NudgeByWave0EBC: every eighth wave tick, along Y by the next of sixteen steps, `wave` its step. */
void stage9_nudge_by_wave(unsigned slot, uint8_t *wave);
/* @routine 0EBB:3E4 FallUpToSpeed7_0EBB: $48 a frame on its Y speed until it reaches 7. */
void stage9_fall_up_to_speed_7(unsigned slot);
/* @routine 0EBB:4B9 CarryPlayerY0EBB: ridden, the player's Y fraction and Y low move by its Y speed. */
void stage9_carry_player_y(unsigned slot, bool ridden);

/* stage9_walkers.c */
void stage9_kind_2b(unsigned slot);
void stage9_kind_2c(unsigned slot);
void stage9_kind_2d(unsigned slot);

/* stage9_flyers.c */
void stage9_kind_3d(unsigned slot);
void stage9_kind_3e(unsigned slot);

/* stage9_message.c */
void stage9_kind_4a(unsigned slot);

/* stage9_water.c */
void stage9_kind_31(unsigned slot);
void stage9_kind_33(unsigned slot);

/* stage9_switch.c */
void stage9_kind_48(unsigned slot);

/* stage9_riser.c */
void stage9_kind_3f(unsigned slot);

/* stage9_hover.c */
void stage9_kind_40(unsigned slot);
void stage9_fall_list_then_clear(unsigned slot);  /* @routine 0EC0:1DC FallListThenClear0EC0 (kinds $3F and $40) */
void stage9_sound_then_debris(unsigned slot);     /* @routine 0EBF:7B5 Sound23ThenDebris0EBF */

/* stage9_diver.c */
void stage9_kind_38(unsigned slot);
void stage9_kind_44(unsigned slot);

/* stage9_bell.c */
void stage9_kind_22(unsigned slot);
void stage9_kind_2a(unsigned slot);

/* A count at place 0 (work_d), which several kinds keep; kind $44 sets kind $45's in the slot before it as it ambushes. */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* place 0 (work_d) */
} Stage9Count;
OBJECT_OWN_FITS(Stage9Count);

/* Kind $3A, a tossed piece: the diver (kind $38) sets its list and frames as it bursts. */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* place 0 (work_d): its frame list (stage9_toss_list) */
    uint8_t frames;                     /* place 1 (work_e): its frames before it becomes debris */
} Stage9Toss;
OBJECT_OWN_FITS(Stage9Toss);

/* Kind $3E, a spark: the swooper (kind $3D) sets its wait and its life as it bursts. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames before it orbits */
    uint8_t life;                       /* place 1 (work_e): frames before it becomes debris */
    uint8_t angle;                      /* place 2 (work_f): its orbit's angle */
} Stage9Spark3E;
OBJECT_OWN_FITS(Stage9Spark3E);

/* Kind $49, which comes in from the side: kind $2B sets its wait's and its first rise's entries as it starts four of them. */
typedef OBJECT_OWN_VIEW {
    uint8_t phase;                      /* place 0 (work_d): the angle of its bob, 2 more a frame */
    uint8_t unused_1;
    uint8_t comings;                    /* place 2 (work_f): counted on each time it comes in */
    uint8_t wait_pick;                  /* place 3 (work_g): its wait's entry */
    uint8_t wait;                       /* place 4 (work_h): frames before it moves */
    uint8_t rise_pick;                  /* place 5 (work_i): its first Y speed's entry */
} Stage9Side;
OBJECT_OWN_FITS(Stage9Side);

/* stage9_kinds.c */
/* @routine 0EBD:577 FallAndDropEmbers0EBD (kinds $2C and $2F, `frames` their frame count) */
void stage9_fall_and_drop_embers(unsigned slot, uint8_t frames);
void stage9_kind_21(unsigned slot);
void stage9_kind_24(unsigned slot);
void stage9_kind_27(unsigned slot);
void stage9_kind_28(unsigned slot);
void stage9_kind_29(unsigned slot);
void stage9_kind_2e(unsigned slot);
void stage9_kind_2f(unsigned slot);
void stage9_kind_30(unsigned slot);
void stage9_kind_32(unsigned slot);
void stage9_kind_34(unsigned slot);
void stage9_kind_36(unsigned slot);
void stage9_kind_39(unsigned slot);
void stage9_kind_3a(unsigned slot);
void stage9_kind_3b(unsigned slot);
void stage9_kind_41(unsigned slot);
void stage9_kind_42(unsigned slot);
void stage9_kind_45(unsigned slot);
void stage9_kind_46(unsigned slot);
void stage9_kind_49(unsigned slot);
void stage9_kind_4e(unsigned slot);
void stage9_kind_4b(unsigned slot);
void stage9_kind_4f(unsigned slot);
void stage9_kind_50(unsigned slot);

/* stage9_rafts.c */
void stage9_kind_23(unsigned slot);
void stage9_kind_43(unsigned slot);

/* stage9_kinds.c (more) */
void stage9_kind_47(unsigned slot);

/* stage9_chain.c */
void stage9_kind_35(unsigned slot);
void stage9_kind_37(unsigned slot);

#endif
