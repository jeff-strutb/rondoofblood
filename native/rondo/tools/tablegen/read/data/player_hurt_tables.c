/*
 * player_hurt_tables.c: the hurt state's two dispatch tables and the stage start's table of demo records, read from the
 * player overlay (data/player_tables.h gives its image). This is the one file that knows where they lie.
 *
 * The two dispatch tables hold the addresses of the original's routines; each address is turned here into the choice it
 * stands for, so the game code never sees an address. The addresses of the routines are those of the record
 * (src/rondo/object/richter_hurt.c, the tags of its routines).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data_internal.h"
#include "data/player_hurt_tables.h"
#include "data/player_tables.h"

enum {
    HURT_STEPS = 0xB22D, HURT_STEP_COUNT = 12, HURT_BY_STATE = 0xB2C1, HURT_STATE_COUNT = 13,
    /* RichterHurtStart, SlideStart, Knocked, Resume, DownStep, Thrown, ThrownLanded, Slide */
    AT_START = 0xB245, AT_SLIDE_START = 0xB574, AT_KNOCKED = 0xB4ED, AT_RESUME = 0xB5AE, AT_DOWN = 0xB5ED,
    AT_THROWN = 0xB457, AT_THROWN_LANDED = 0xB4C5, AT_SLIDE = 0xB576,
    /* RichterHurtFromStand, FromCrouch, InAir (the climbing handler is the one left) */
    AT_FROM_STAND = 0xB2DB, AT_FROM_CROUCH = 0xB30F, AT_IN_AIR = 0xB333
};

static unsigned word_at(unsigned address)
{
    unsigned base;
    const uint8_t *image = player_overlay_image(&base);

    if (address < base || address + 1 - base >= 0x4000) {
        fprintf(stderr, "player: a read outside the player overlay\n");
        exit(1);
    }
    return image[address - base] | image[address + 1 - base] << 8;
}

HurtReaction player_hurt_reaction(unsigned state)
{
    switch (word_at(HURT_BY_STATE + 2 * (state % HURT_STATE_COUNT))) {
    case AT_FROM_STAND:
        return HURT_REACTION_FROM_STAND;
    case AT_FROM_CROUCH:
        return HURT_REACTION_FROM_CROUCH;
    case AT_IN_AIR:
        return HURT_REACTION_IN_AIR;
    default:
        return HURT_REACTION_WHILE_CLIMBING;
    }
}

HurtStepKind player_hurt_step_kind(unsigned step)
{
    switch (word_at(HURT_STEPS + 2 * (step % HURT_STEP_COUNT))) {
    case AT_START:
        return HURT_STEP_START;
    case AT_SLIDE_START:
        return HURT_STEP_SLIDE_START;
    case AT_KNOCKED:
        return HURT_STEP_KNOCKED;
    case AT_RESUME:
        return HURT_STEP_RESUME;
    case AT_DOWN:
        return HURT_STEP_DOWN;
    case AT_THROWN:
        return HURT_STEP_THROWN;
    case AT_THROWN_LANDED:
        return HURT_STEP_THROWN_LANDED;
    default:
        return HURT_STEP_SLIDE;
    }
}

/* The demo record each stage program's start points the demo reader at, in the order of the ResetStageVariables tags
   (024D, 050D, 05BD, 071D, 07CD, 087D, 092D, 09DD, 0A8D, 0B3D, 0BED, 0C9D, 0D4D, 0DFD, 0EAD, 0F5D, 100D, 10BD, 116D, 12CD,
   160D, 16BD, 18CD, then 13ED, the secret stage 12's: ResetKernelWords13ED). Each value is the immediate pair of the copy's two stores. */
static const uint16_t demo_record[PLAYER_STAGE_PROGRAMS] = {
    0xC20D, 0xCE66, 0xBE15, 0xC24E, 0xDC50, 0xC3AA, 0xDB8F, 0xC274, 0xDDD7, 0xD46F, 0xDA06, 0xC31A,
    0xD937, 0xC15C, 0xB389, 0xB1F3, 0xD556, 0xC58C, 0xDB63, 0xD25A, 0xD916, 0xBF26, 0xC373, 0xC64B
};

#define DEMO_BANK 8                     /* the demo's record lies in this bank above the RAM base and the next */
#define DEMO_WINDOW (40u * 1024u)       /* where the two were mapped */
#define DEMO_BYTES (2u * BANK_BYTES)

DemoPadRecord player_stage_demo_pad(unsigned program)
{
    DemoPadRecord none = { 0, 0 };
    unsigned address, at;

    if (program >= PLAYER_STAGE_PROGRAMS) {
        fprintf(stderr, "player: no stage program %u\n", program);
        exit(1);
    }
    address = demo_record[program];
    at = address - DEMO_WINDOW;
    if (address < DEMO_WINDOW || at >= DEMO_BYTES)
        return none;
    return (DemoPadRecord){ loaded_bank(DEMO_BANK) + at, DEMO_BYTES - at };
}

/* Which stage program (the index into the 23 ResetStageVariables copies above) a stage runs: the program whose overlay sector lies
   in the sectors the stage's second scene reads (stages.csv and the scene's reads in the package's manifest). -1: the stage has no
   program (stages 1, 3, 13 and 15 and the secret stages 1, 11 and 13 are scenes of the screens, not stages). The secret stage 12's
   second scene ($4E) reads the program at $13E9, whose StageStart calls its copy at 13ED:0CB (program 23). */
int player_stage_program(unsigned stage, bool secret)
{
    static const signed char main_stage[17] = { 0, -1, 1, -1, 4, 6, 8, 10, 12, 14, 16, 18, 19, -1, 20, -1, 22 };
    static const signed char secret_stage[15] = { 0, -1, 2, 3, 5, 7, 9, 11, 13, 15, 17, -1, 23, -1, 21 };

    if (secret)
        return stage < 15 ? secret_stage[stage] : -1;
    return stage < 17 ? main_stage[stage] : -1;
}
