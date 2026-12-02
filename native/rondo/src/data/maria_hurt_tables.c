/*
 * maria_hurt_tables.c: the hurt state's tables, read from Maria's overlay (data/maria_tables.h gives its image). This is the
 * one file that knows where they lie.
 *
 * The two dispatch tables hold the addresses of the original's routines; each address is turned here into the choice it stands
 * for, so the game code never sees an address. The addresses of the routines are those of the record
 * (src/rondo/object/maria_hurt.c, the tags of its routines).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_hurt_tables.h"
#include "data/maria_tables.h"

enum {
    HURT_STEPS = 0xB28E, HURT_STEP_COUNT = 12, HURT_BY_STATE = 0xB33C, HURT_STATE_COUNT = 18,
    THROW_KINDS = 0xB4B3, THROW_SPEEDS = 0xB4C4, THROWN_LAND_SPEEDS = 0xB56A, KNOCK_SPEEDS = 0xB653,
    /* MariaHurtStart, SlideStart, Knocked, Resume, DownStep, Thrown, ThrownLanded, Slide */
    AT_START = 0xB2F3, AT_SLIDE_START = 0xB61D, AT_KNOCKED = 0xB593, AT_RESUME = 0xB657, AT_DOWN = 0xB68A,
    AT_THROWN = 0xB50D, AT_THROWN_LANDED = 0xB56E, AT_SLIDE = 0xB61F,
    /* MariaHurtFromStand, FromCrouch, InAir, WhileClimbing, KnockUp, FromItem4, FromSequence */
    AT_FROM_STAND = 0xB36C, AT_FROM_CROUCH = 0xB3A4, AT_IN_AIR = 0xB3C8, AT_WHILE_CLIMBING = 0xB3E4, AT_KNOCK_UP = 0xB37C,
    AT_FROM_ITEM4 = 0xB360, AT_FROM_SEQUENCE = 0xB365
};

static uint8_t byte_at(unsigned address)
{
    unsigned base;
    const uint8_t *image = maria_overlay_image(&base);

    if (address < base || address - base >= 0x4000) {
        fprintf(stderr, "maria: a read outside Maria's overlay\n");
        exit(1);
    }
    return image[address - base];
}

static unsigned word_at(unsigned address)
{
    return byte_at(address) | byte_at(address + 1) << 8;
}

MariaHurtReaction maria_hurt_reaction(unsigned state)
{
    switch (word_at(HURT_BY_STATE + 2 * (state % HURT_STATE_COUNT))) {
    case AT_FROM_STAND:
        return MARIA_HURT_FROM_STAND;
    case AT_FROM_CROUCH:
        return MARIA_HURT_FROM_CROUCH;
    case AT_IN_AIR:
        return MARIA_HURT_IN_AIR;
    case AT_WHILE_CLIMBING:
        return MARIA_HURT_WHILE_CLIMBING;
    case AT_KNOCK_UP:
        return MARIA_HURT_KNOCK_UP;
    case AT_FROM_ITEM4:
        return MARIA_HURT_FROM_ITEM4;
    case AT_FROM_SEQUENCE:
        return MARIA_HURT_FROM_SEQUENCE;
    default:
        return MARIA_HURT_UNKNOWN;
    }
}

MariaHurtStepKind maria_hurt_step_kind(unsigned step)
{
    switch (word_at(HURT_STEPS + 2 * (step % HURT_STEP_COUNT))) {
    case AT_START:
        return MARIA_STEP_START;
    case AT_SLIDE_START:
        return MARIA_STEP_SLIDE_START;
    case AT_KNOCKED:
        return MARIA_STEP_KNOCKED;
    case AT_RESUME:
        return MARIA_STEP_RESUME;
    case AT_DOWN:
        return MARIA_STEP_DOWN;
    case AT_THROWN:
        return MARIA_STEP_THROWN;
    case AT_THROWN_LANDED:
        return MARIA_STEP_THROWN_LANDED;
    case AT_SLIDE:
        return MARIA_STEP_SLIDE;
    default:
        return MARIA_STEP_UNKNOWN;
    }
}

uint8_t maria_hurt_throw_kind(unsigned state)
{
    return byte_at(THROW_KINDS + state);
}

uint16_t maria_knock_speed(unsigned side)
{
    return (uint16_t)word_at(KNOCK_SPEEDS + 2 * (side & 1));
}

uint16_t maria_throw_speed_x(unsigned side)
{
    return (uint16_t)word_at(THROW_SPEEDS + 2 * (side & 1));
}

uint16_t maria_thrown_land_speed_x(unsigned side)
{
    return (uint16_t)word_at(THROWN_LAND_SPEEDS + 2 * (side & 1));
}
