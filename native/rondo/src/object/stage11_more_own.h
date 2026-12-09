/*
 * stage11_more_own.h: the own-state views of object/stage11_more.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE11_MORE_OWN_H
#define RONDO_OBJECT_STAGE11_MORE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t carried;                    /* place 0 (work_d): 1 while the player rides it (it is already sinking) */
    uint8_t line;                       /* place 1 (work_e): the Y low byte it rises to and holds */
    uint8_t direction;                  /* place 2 (work_f): 0 or 1, the way of its pacing */
    uint16_t count;                     /* places 3 and 4 (work_g, work_h): frames left of its leg */
    uint8_t settle;                     /* place 5 (work_i): frames it waits after the player leaves before it carries again */
    uint16_t level_x;                   /* places 6 and 7 (work_j, work_k): its X in the level when it was loaded (its pixel plus the scroll's) */
} Stage11Carrier;
OBJECT_OWN_FITS(Stage11Carrier);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames it stays in state 2 */
    uint8_t side;                       /* place 1 (work_e): the player's side when it was touched: the list it plays */
} Stage11Touch;
OBJECT_OWN_FITS(Stage11Touch);

typedef OBJECT_OWN_VIEW {
    uint8_t accel_row;                  /* place 0 (work_d): 1 when it faces left (the second row of its acceleration) */
    uint8_t leap;                       /* place 1 (work_e): the kind of leap its creator gave it (0, 1 or 2) */
    uint8_t frames;                     /* place 2 (work_f): frames it flies before it goes on */
} Stage11Leap;
OBJECT_OWN_FITS(Stage11Leap);

typedef OBJECT_OWN_VIEW {
    uint16_t wave;                      /* places 0 and 1 (work_d, work_e): the angle of its wave (its high byte), turned on by $0280 a frame */
    uint8_t marked;                     /* place 2 (work_f): set to 1 at the start by one in four of them (nothing reads it) */
} Stage11Wave;
OBJECT_OWN_FITS(Stage11Wave);

/* The head's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it heads at (it starts at $F0) */
    uint8_t count;                      /* place 1 (work_e): frames before it goes once it has burst (state 4) */
    uint8_t unused_2_3[2];
    uint8_t bob;                        /* place 4 (work_h): the angle of the swell of its speed, turned on by 2 a frame */
} Stage11Head;
OBJECT_OWN_FITS(Stage11Head);

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
/* A segment's own state (kind $3E), which the head sets in the six slots two after it. */
typedef OBJECT_OWN_VIEW {
    uint8_t lag;                        /* place 0 (work_d): frames it waits, once the head has started homing, before it takes its frame */
    uint16_t angle;                     /* places 1 and 2 (work_e, work_f): the angle it is put out at (its high byte), 8.8 */
    uint16_t phase;                     /* places 3 and 4 (work_g, work_h): the angle of the swell of its angle's turn (its high byte), 8.8 */
    uint8_t rate;                       /* place 5 (work_i): which of the four steps of the phase it takes, counted on at each wrap of the phase */
    uint16_t radius;                    /* places 6 and 7 (work_j, work_k): how far out it is put, 8.8 (it grows to 6 pixels) */
    uint8_t leader;                     /* place 8 (work_l): the slot of the head */
    uint8_t number;                     /* place 9 (work_m): its number, 0 to 5 (number 0 is put on the object two before it, 4 pixels down; the others on the one before them) */
    uint8_t life;                       /* place 10 (work_n): frames before it bursts (0: not set) */
} Stage11Segment;
#pragma pack(pop)
OBJECT_OWN_FITS(Stage11Segment);

#endif
