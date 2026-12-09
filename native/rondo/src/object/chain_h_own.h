/*
 * chain_h_own.h: the own-state view of object/chain.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_CHAIN_H_OWN_H
#define RONDO_OBJECT_CHAIN_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The chain's shot's own state (stage 7's kind $42, stage 8's $24), which the head starts. */
typedef OBJECT_OWN_VIEW {
    uint8_t owner;                      /* the head that started it */
    uint8_t link;                       /* the link it rides down from */
    uint8_t ticks;                      /* its frames on each link */
    uint8_t unused[5];
    uint8_t becomes;                    /* stage 8's: the kind it becomes in its last state */
} ChainShot;
OBJECT_OWN_FITS(ChainShot);
OBJECT_OWN_PLACE(ChainShot, becomes, 8);

#endif
