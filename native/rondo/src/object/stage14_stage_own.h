/*
 * stage14_stage_own.h: the own-state views of object/stage14_stage.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE14_STAGE_OWN_H
#define RONDO_OBJECT_STAGE14_STAGE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $24's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t height;                     /* the height of its block the last frame it carried the player */
    uint8_t carrying;                   /* 1 while it carries him */
} Stage14WalkwayOwn;
OBJECT_OWN_FITS(Stage14WalkwayOwn);

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
/* Kind $2A's own state (kinds $2A and $AA): a ring of twelve links that swings; every link but the first follows the one before. */
typedef OBJECT_OWN_VIEW {
    uint8_t role;                       /* 0 the head, 1 a link, 2 the last link (a block), 3 the one before it */
    uint8_t count;                      /* the head's swing, counts every frame */
    uint8_t follows;                    /* the slot of the link before it */
    uint32_t x_before;                  /* its X before it moved */
    uint8_t kept_angle;                 /* the angle it had before: its turn's */
    uint8_t angle;                      /* the angle it moves along */
    int16_t kept_vx;                    /* the X speed it had before */
    int16_t kept_vy;                    /* the Y speed it had before */
} Stage14RingOwn;
#pragma pack(pop)
OBJECT_OWN_FITS(Stage14RingOwn);

/* Kind $41's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t height;                     /* the height of its block */
    uint8_t pressed;                    /* 1 while he stands on it */
} Stage14CrushOwn;
OBJECT_OWN_FITS(Stage14CrushOwn);

/* Kind $43's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of its waits */
    uint8_t laps;                       /* its waits counted */
    bool struck;                        /* once kind 7 (the thrown item) caught it */
} Stage14DoorOwn;
OBJECT_OWN_FITS(Stage14DoorOwn);

/* Kind $54's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* place 0 (work_d): frames to the end, 2 a frame */
} Stage14ExitOwn;
OBJECT_OWN_FITS(Stage14ExitOwn);

#endif
