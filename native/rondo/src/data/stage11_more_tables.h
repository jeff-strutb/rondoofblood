/*
 * stage11_more_tables.h: the tables of stage 11's objects' overlay (sector 1179) that the kinds of object/stage11_more*.c,
 * stage11_flyer.c and stage11_bank4.c read, and the tables of the stage's bank four (its code at $8000 to $9FFF, which the leaper and
 * the thrower run in), read where the original's code read them. A place never leaves data/. A list is the animation list a kind steps
 * (pairs of a hold and a frame, ended by a hold of 0).
 */
#ifndef RONDO_DATA_STAGE11_MORE_TABLES_H
#define RONDO_DATA_STAGE11_MORE_TABLES_H

#include <stdint.h>

typedef enum Stage11MoreTable {
    /* kind $25, the flyer (the overlay) */
    S11M_FLYER_WAITS,               /* its weaving count at its start, by two random bits */
    S11M_FLYER_EDGE_X,              /* where it starts along X: words, three rows of eight (scroll left, still, scroll right) */
    S11M_FLYER_EDGE_Y,              /* and its Y low byte, by two random bits */
    S11M_FLYER_WEAVE_WAITS,         /* what it waits after its dive: pairs (low, high) of a 16-bit count, eight of them */
    S11M_FLYER_WEAVE_LIST,          /* its frame lists: weaving */
    S11M_FLYER_RISE_LIST,           /* rising */
    S11M_FLYER_WALK_LIST,           /* turning and walking */
    S11M_FLYER_WALK_SPEEDS,         /* its walking X speed words by facing */
    S11M_FLYER_CHOICES,             /* what it does next, by the high nibble of a random byte: 0 state 6, 1 state 4, 2 the hop */
    S11M_FLYER_FACING_SPEEDS,       /* its X speed words by facing, after a hop */
    S11M_FLYER_SPIT_LIST,           /* spitting */
    S11M_FLYER_BOUNCE_SPEEDS,       /* its Y speed word for each of its two bounces */
    S11M_FLYER_SLIDE_STEPS,         /* its X speed's step by facing while it slides */
    S11M_FLYER_FALL_LIST,           /* its last list, flashing as it falls (the leaper's, too) */
    /* kinds $26 and $28 (the stage's bank four) */
    S11M_THROWER_PIECES,            /* the kind a piece of the thrower's is, by the low three bits of its count */
    S11M_THROWER_WAITS,             /* the least wait of its throw by its start argument less 2 */
    S11M_LEAPER_STARTS,             /* the leaper's start: two rows (X speed word, X pixel word) */
    S11M_LEAPER_Y,                  /* its Y low byte by two random bits */
    S11M_LEAPER_LIST,               /* its frame list */
    S11M_LEAPER_LEAPS,              /* its leaps: eight rows (X speed word, Y speed word) */
    /* kind $29, the carrier */
    S11M_CARRIER_RANGES,            /* the count of its first leg by its start argument: words */
    S11M_CARRIER_PACES,             /* the count of each of its legs by its start argument: words */
    S11M_CARRIER_TARGETS,           /* the X speed it reaches by its direction: words */
    S11M_CARRIER_STEPS,             /* and the step it takes toward it: words */
    /* kind $3A */
    S11M_TOUCH_LISTS,               /* its frame lists: a word each by its side */
    /* kind $32 */
    S11M_LEAP_SPEEDS,               /* its X speed words by the kind of its leap (0 and 1) */
    S11M_LEAP_REACHES,              /* its X speed words by the player's distance over 32 (the kind 2 leap) */
    S11M_LEAP_SPEEDS_HIGH,          /* its speeds' high bytes by the kind of its leap: pairs (X, Y) */
    S11M_LEAP_LIST,                 /* its frame list */
    S11M_LEAP_ACCEL,                /* its acceleration by its second kind: rows of (step word, target word) */
    /* kinds $33 and $35 */
    S11M_HELD_SPEEDS,               /* kind $33: its X speed's high byte by the facing of the object after it */
    S11M_ARM_SPEEDS,                /* kind $35: its X speed words by facing */
    /* kind $38 */
    S11M_WAVE_LIST,                 /* its frame list */
    /* kind $3C */
    S11M_PIECE_WAITS,               /* the wait of each of the six pieces it bursts into */
    S11M_HOME_LIST,                 /* its frame list while it homes */
    /* kind $3E */
    S11M_SEGMENT_FRAMES,            /* the frame a segment takes by its number */
    S11M_SEGMENT_RATES,             /* its orbit's phase step: four words */
    /* kind $2B, the walker */
    S11M_WALKER_FACES,              /* whether it turns to the player, by its state */
    S11M_WALKER_LISTS,              /* its walking lists: a word each (forward, back) */
    S11M_WALKER_SPEEDS,             /* its walking X speed's high byte by its side */
    S11M_WALKER_HOP_SPEEDS,         /* its hop's X speed's high byte by its facing */
    S11M_WALKER_COUNTS,             /* the wait of each of its next steps (four) */
    S11M_WALKER_STEP_SPEEDS,        /* its step's X speed's high byte by its side */
    S11M_WALKER_STEP_LIST,          /* its step's frame list */
    S11M_WALKER_LEAPS,              /* its leap's X speed words by the player's distance over 32 */
    S11M_WALKER_CROUCH_LIST,        /* its crouch's frame list */
    S11M_WALKER_LAND_LIST,          /* its fall's frame list */
    S11M_WALKER_SIDE_SPEEDS,        /* its launch's X speed words by the player's side */
    S11M_WALKER_PIECES,             /* the eight pieces it shatters into: rows of six (picture, life, X speed high and low, Y speed high and low) */
    S11M_WALKER_BOX_ROWS,           /* its hit box's row by its frame less $29 */
    S11M_WALKER_BOXES,              /* and the row's hit box: rows of four (X offset, Y offset, half width, half height) */
    /* kind $2F, the guard */
    S11M_GUARD_FACES,               /* whether it turns to the player, by its state */
    S11M_GUARD_ROWS,                /* its walks: rows of four (list word, X speed word), by the kind of walk 0 to 3 */
    S11M_GUARD_PICKS,               /* what it does next, by the pick (low three bits of its count): an index in the next table */
    S11M_GUARD_STATES,              /* the state each of those indexes is */
    S11M_GUARD_WAITS,               /* the wait before its next pick, by two bits of the player's distance sum */
    S11M_GUARD_LUNGES,              /* its lunge's X speed high byte by facing */
    S11M_GUARD_LUNGE_LIST,          /* its lunge's list */
    S11M_GUARD_STOMP_WAITS,         /* the wait after its stomp by two bits of the player's distance sum */
    S11M_GUARD_STOMP_LISTS,         /* its stomp's list by whether the player is above (words) */
    S11M_GUARD_PACE_LIST,           /* its keeping-pace list */
    S11M_GUARD_STRIKE_SPEEDS,       /* its strike's X speed by frame and facing: rows of two words */
    S11M_GUARD_STRIKE_LIST,         /* its strike's list */
    S11M_GUARD_SHED_LIST,           /* its last list */
    S11M_GUARD_SHED_COUNTS,         /* the eight counts it sheds a piece at */
    S11M_GUARD_SHED_SPEEDS,         /* and each piece's speeds' high bytes (X, Y) */
    /* kind $31, the keeper */
    S11M_KEEPER_FACES,              /* whether it turns to the player, by its state */
    S11M_KEEPER_HOLD_OFFSETS,       /* where it holds the object before it, by its frame from $42: pairs of speeds' high bytes (X, Y) */
    S11M_KEEPER_WALK_SPEEDS,        /* its walking X speed words by side */
    S11M_KEEPER_WALK_LIST,          /* its walking list */
    S11M_KEEPER_WAITS,              /* its waits by its pattern step (eight) */
    S11M_KEEPER_CYCLES,             /* its next substate by its start argument and its pattern step: rows of 16 */
    S11M_KEEPER_CAST_LIST_1,        /* its three casts' lists */
    S11M_KEEPER_CAST_LIST_2,
    S11M_KEEPER_CAST_LIST_3,
    S11M_KEEPER_STEP_LIST,          /* its stepping list */
    S11M_KEEPER_STEP_SPEEDS,        /* and its X speed words by facing */
    S11M_KEEPER_HOPS,               /* its hops' Y speed words, seven */
    S11M_KEEPER_RISE_LIST,          /* its last list */
    S11M_KEEPER_THROW_COUNTS,       /* the eight counts it throws a piece at */
    S11M_KEEPER_THROW_SPEEDS,       /* and each piece's speeds' high bytes (X, Y) */
    /* kind $34, the boss */
    S11M_BOSS_FACES,                /* whether it turns to the player, by its state */
    S11M_BOSS_BOX_ROWS,             /* its hit box's row by its frame less 2 */
    S11M_BOSS_BOXES,                /* and the row's hit box: rows of four (X offset, Y offset, half width less 8, half height) */
    S11M_BOSS_HOLD_OFFSETS,         /* where it holds the object before it, by its frame from 2: pairs of speeds' high bytes (X, Y) */
    S11M_BOSS_CYCLE,                /* the substate of its next move, by its cycle (eight) */
    S11M_BOSS_DASH_SPEEDS,          /* its X speed's high byte by its heading while it looks ahead and dashes */
    S11M_BOSS_WALK_LIST,            /* its walking list (the dash's, too) */
    S11M_BOSS_CHARGE_LIST,          /* its charge's list */
    S11M_BOSS_CHARGE_SPEEDS,        /* and its X speed's high byte by facing */
    S11M_BOSS_RUN_LIST,             /* its run's list */
    S11M_BOSS_RUN_SPEEDS,           /* and its X speed's high byte by facing */
    S11M_BOSS_RAM_SPEEDS,           /* its ram's X speed's high byte by facing */
    S11M_BOSS_RAM_LIST,             /* and its list */
    S11M_BOSS_THROW_LIST,           /* its throw's list */
    S11M_BOSS_WAITS,                /* the count of its next look by the rounds it has made (four) */
    S11M_BOSS_SHED_LIST,            /* its end's list */
    S11M_BOSS_SHED_COUNTS,          /* the eight counts it sheds a piece at */
    S11M_BOSS_SHED_SPEEDS,          /* and each piece's speeds' high bytes (X, Y) */
    S11M_TABLE_COUNT
} Stage11MoreTable;

const uint8_t *stage11_more_bytes(Stage11MoreTable table);
/* The list the pointer word `offset` bytes into a table names (a row of a table of rows whose first word points to a list). */
const uint8_t *stage11_more_list_at(Stage11MoreTable table, unsigned offset);
/* The list the word at `index` of a table of list pointers names (the original's pointer words, which name places of the overlay). */
const uint8_t *stage11_more_list_by_word(Stage11MoreTable table, unsigned index);

#endif
