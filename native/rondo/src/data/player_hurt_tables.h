/*
 * player_hurt_tables.h: the tables of the hurt state and of the stage start that are choices, not elements: which
 * reaction a hit starts by the state he was in, which handler a step of the hurt state runs, and each stage's demo
 * record. They are generated at build time as typed arrays (player_hurt_data.h, written by tools/tablegen/gen_player_hurt.c)
 * that player_hurt_tables.c indexes.
 */
#ifndef RONDO_PLAYER_HURT_TABLES_H
#define RONDO_PLAYER_HURT_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/stage_id.h"

/* The way a hit reacts, chosen by the state he was hit in (RichterHurtByState, thirteen words). */
typedef enum HurtReaction {
    HURT_REACTION_FROM_STAND,           /* standing or walking */
    HURT_REACTION_FROM_CROUCH,          /* crouched, or landing from a hard fall */
    HURT_REACTION_IN_AIR,               /* in the air, falling, or already hurt */
    HURT_REACTION_WHILE_CLIMBING        /* on a ledge */
} HurtReaction;

/* What a step of the hurt state does (RichterHurtSteps, twelve words). */
typedef enum HurtStepKind {
    HURT_STEP_START,                    /* the hit's first step */
    HURT_STEP_SLIDE_START,
    HURT_STEP_KNOCKED,
    HURT_STEP_RESUME,
    HURT_STEP_DOWN,
    HURT_STEP_THROWN,
    HURT_STEP_THROWN_LANDED,
    HURT_STEP_SLIDE
} HurtStepKind;

HurtReaction player_hurt_reaction(unsigned state);
HurtStepKind player_hurt_step_kind(unsigned step);

/* The stage programs (the stage overlays whose start resets the demo), in the order of the routines' tags. */
#define PLAYER_STAGE_PROGRAMS 24
/* One pair of a demo's record: a count of frames (not 0) and the pad held for them. */
typedef struct DemoPadPair {
    uint8_t frames;
    uint8_t pad;
} DemoPadPair;
/* The demo record the stage program's start points the demo reader at: `count` pairs, then the record's end (a pair of 0 frames, or
   the end of the bytes the record lies in); none (NULL, 0) when the record is at once at its end. Valid for the life of the program. */
typedef struct DemoPadRecord {
    const DemoPadPair *pairs;
    unsigned count;
} DemoPadRecord;
DemoPadRecord player_stage_demo_pad(unsigned program);
/* The stage program a stage (0 to 16, or a secret stage 0 to 14) runs, or -1 when the stage has none. */
int player_stage_program(StageId stage);

#endif
