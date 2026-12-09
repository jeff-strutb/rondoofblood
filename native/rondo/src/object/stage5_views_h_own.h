/*
 * stage5_views_h_own.h: the own-state views of object/stage5_views.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE5_VIEWS_H_OWN_H
#define RONDO_OBJECT_STAGE5_VIEWS_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint16_t timer;                     /* frames counted down */
    uint16_t angle_wait;                /* frames to its next turn, counted down */
    uint8_t lists;                      /* lists finished, counted on; bit 0 picks the list it steps */
    uint8_t phase;                      /* the phase it picked (the count of the toss it makes) */
    uint8_t side;                       /* the piece's pick: 0, or 3 (the entries the other lists are on): the side and the frame it shows */
    uint8_t phase_wait;                 /* frames its phase waits */
    uint8_t unused;
    uint8_t first;                      /* the group's first slot (the leader's own, then the first numbered) */
    uint8_t last;                       /* the group's last slot */
} Stage5GroupMark;
OBJECT_OWN_FITS(Stage5GroupMark);

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* the count the toss carried; kind $29: its picture and list (the sprite set is this plus 3) */
    uint8_t wait;                       /* kind $28: frames to its next state; kind $29: frames it lives */
    uint8_t parent;                     /* the slot of the object that started it, which it follows in Y */
} Stage5Tossed;
OBJECT_OWN_FITS(Stage5Tossed);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of its walk, wait or spring away */
    uint8_t frames;                     /* frames it has run (the same place in kind $2C's view) */
    uint8_t row;                        /* the row of the speed table it takes (a nibble) */
    uint8_t rise_height;                /* the height (whole pixels) its chase rises to */
    uint8_t facing;                     /* the facing it kept when it sprang away */
} Stage5Counter;
OBJECT_OWN_FITS(Stage5Counter);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames before it moves on a state */
    uint8_t count;                      /* frames to its last state */
    uint8_t angle;                      /* the angle it moves along */
} Stage5Orbiter;
OBJECT_OWN_FITS(Stage5Orbiter);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of its pause, or its turn at random */
    uint8_t frames;                     /* frames it has run (the same place in kind $2A's view) */
    uint8_t side;                       /* the side it faces, or faces away from; the player's side in a hop */
    uint8_t phases;                     /* phases stepped, counted on (its low two bits pick the pause) */
    uint8_t hop_wait;                   /* frames of its landing or hop */
    uint8_t slash_ended;                /* 1 once its slash has ended (it can then be hurt) */
} Stage5Slasher;
OBJECT_OWN_FITS(Stage5Slasher);

typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* frames it has run */
    uint8_t angle;                      /* the angle it flies at */
    uint16_t speed;                     /* the speed (8.8) it curves at */
    uint8_t aim_row;                    /* which row of the aim tables comes next */
    uint8_t spark_count;                /* the count the dying one sparks at */
    uint8_t turn_count;                 /* the count to its next turn */
    uint8_t wait;                       /* frames of its wait or flight */
    uint8_t held_slot;                  /* the slot of the object it grabbed or holds it */
} Stage5Pale;
OBJECT_OWN_FITS(Stage5Pale);

typedef OBJECT_OWN_VIEW {
    uint8_t face;                       /* kind $34: the pick of its frame; kind $35: the walker's frame it was thrown at */
    uint8_t life;                       /* frames it lives */
} Stage5Shed;
OBJECT_OWN_FITS(Stage5Shed);

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* kinds $38 and $3C: frames of a wait or count down */
    uint8_t pause;                      /* frames of its pause between attacks */
    uint8_t walk_direction;             /* 0 walking left, 1 walking right */
    uint8_t attacks_made;               /* attacks made (its low two bits pick the next pause) */
    uint8_t attack_order_index;         /* the count the next attack is picked by */
    uint8_t frames;                     /* frames it has run (the head, stage5_c.c) */
    uint8_t body_released;              /* 1 once its body has been let go (the head, stage5_c.c) */
    uint8_t throws_left;                /* repeats of a throw left */
    uint8_t dissolve_step;              /* the dissolve's step */
} Stage5Carrier;
OBJECT_OWN_FITS(Stage5Carrier);

#endif
