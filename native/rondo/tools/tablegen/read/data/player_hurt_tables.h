/*
 * player_hurt_tables.h: the tables of the hurt state and of the stage start that are choices, not elements: which
 * reaction a hit starts by the state he was in, which handler a step of the hurt state runs, and each stage's demo
 * record. Where each lies in the player's overlay is written once, in player_hurt_tables.c.
 */
#ifndef RONDO_PLAYER_HURT_TABLES_H
#define RONDO_PLAYER_HURT_TABLES_H

#include <stdbool.h>
#include <stdint.h>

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
/* The demo record the stage program's start points the demo reader at (the pointer ResetStageVariables* leaves): pairs of a count of
   frames and a pad, in the demo's two banks, `bytes` of them from there on; none (NULL, 0) when the pointer names nothing in them. */
typedef struct DemoPadRecord {
    const uint8_t *pairs;
    unsigned bytes;
} DemoPadRecord;
DemoPadRecord player_stage_demo_pad(unsigned program);
/* The stage program a stage (0 to 16, or a secret stage 0 to 14) runs, or -1 when the stage has none. */
int player_stage_program(unsigned stage, bool secret);

#endif
