/*
 * stage6_h_own.h: the own-state views of object/stage6.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE6_H_OWN_H
#define RONDO_OBJECT_STAGE6_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $2F, which starts kind $2A when seven slots in a row are empty. */
typedef OBJECT_OWN_VIEW { uint8_t wait; /* frames to its next try */ } Stage6Spawner;
OBJECT_OWN_FITS(Stage6Spawner);

/* Kind $2B, a part of the ring kind $2A starts. */
typedef OBJECT_OWN_VIEW {
    uint8_t phase;                      /* how far along the ring its swing is (the parts' are four apart) */
    uint8_t unused;
    uint8_t direction;                  /* the direction it moves along: its top four bits pick the frame, bit 7 reverses it */
    uint8_t unused2[2];
    uint8_t number;                     /* its place in the ring, 0 to 5; the last (5) turns on the player and drops */
    uint8_t last_pick;                  /* the last part's pick at random */
} Stage6RingPart;
OBJECT_OWN_FITS(Stage6RingPart);
OBJECT_OWN_PLACE(Stage6RingPart, number, 5);
OBJECT_OWN_PLACE(Stage6RingPart, last_pick, 6);

/* Kind $45, which waits to be pushed. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames it waits once pushed, counted down */
    uint8_t side;                       /* the side of it the player pushed from: picks the list it plays */
} Stage6Pushed;
OBJECT_OWN_FITS(Stage6Pushed);

/* Kind $3D, which sets the level's Y word step by step. */
typedef OBJECT_OWN_VIEW { uint8_t step; /* the step it is at, 0 to 3; at 4 it removes itself */ } Stage6Level;
OBJECT_OWN_FITS(Stage6Level);

/* Kind $4D, the light the player lights. */
typedef OBJECT_OWN_VIEW {
    uint8_t hold;                       /* frames it waits */
    uint8_t rise;                       /* frames it rises before it becomes what it holds */
} Stage6Light;
OBJECT_OWN_FITS(Stage6Light);

/* Kind $4A, the piece that arcs and sheds. */
typedef OBJECT_OWN_VIEW { uint8_t pick; /* which arc: its frame and its speeds */ } Stage6Arc;
OBJECT_OWN_FITS(Stage6Arc);

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
/* Kind $4B, the one that steers round a slot. The object it circles is its start argument. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the angle it moves along, turned toward its point by $10 a frame */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t point;                      /* which of the eight points round the object it steers at */
    uint8_t wait;                       /* frames to its next point */
    uint8_t unused_5, unused_6, unused_7, unused_8, unused_9, unused_10, unused_11;
    uint8_t find_wait;                  /* place 12: WaitForSlotThenFind's count before it looks for a kind $C9 */
} Stage6Steerer;
#pragma pack(pop)
OBJECT_OWN_FITS(Stage6Steerer);

/* Kind $23, which waits for hits and spawns what comes next. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t hits;                       /* the hits it had when it was struck enough; $FF spawns the shard kind */
} Stage6HitSpawner;
OBJECT_OWN_FITS(Stage6HitSpawner);

/* Kind $3C, the one that turns when hit. */
typedef OBJECT_OWN_VIEW { uint8_t wait; /* frames it waits turned round */ } Stage6Turner;
OBJECT_OWN_FITS(Stage6Turner);

/* Kind $27, the flier that bobs. The angle it bobs on runs on by $0280 a frame. */
typedef OBJECT_OWN_VIEW {
    uint16_t phase;                     /* the angle it bobs on, 8.8 */
    uint8_t variant;                    /* 1 for the one in the other colour */
} Stage6Flier;
OBJECT_OWN_FITS(Stage6Flier);

/* Kinds that sound once (kind $3F, the pair that sinks, and its neighbours). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[2];
    uint8_t sound_made;                 /* 1 once the sound has been made */
} Stage6SoundsOnce;
OBJECT_OWN_FITS(Stage6SoundsOnce);
OBJECT_OWN_PLACE(Stage6SoundsOnce, sound_made, 2);

/* Kind $29, the leaper. */
typedef OBJECT_OWN_VIEW { uint8_t action; /* the action it picked: which speeds its leap takes */ } Stage6Leaper;
OBJECT_OWN_FITS(Stage6Leaper);

/* Kind $2E, a piece kind $2C bursts into. */
typedef OBJECT_OWN_VIEW {
    uint8_t pick;                       /* which list it plays */
    uint8_t life;                       /* frames it lives */
} Stage6ShardOwn;
OBJECT_OWN_FITS(Stage6ShardOwn);

/* Kind $30, the thrower of knives; its last slot stands at the hit tests' hit-kind place, which it shares with them. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[4];
    uint8_t round;                      /* throws begun: its bit 0 picks the list of its walk */
    uint8_t pick;                       /* what it throws: its list and the kind thrown */
    uint8_t set;                        /* 0, or 6 when it throws reversed: the offset of the lists it plays */
    uint8_t repeats;                    /* throws it makes */
    uint8_t unused2;
    uint8_t first;                      /* the first slot of its pack */
    uint8_t last;                       /* the last slot of its pack */
} Stage6Thrower;
OBJECT_OWN_FITS(Stage6Thrower);
OBJECT_OWN_PLACE(Stage6Thrower, round, 4);
OBJECT_OWN_PLACE(Stage6Thrower, pick, 5);
OBJECT_OWN_PLACE(Stage6Thrower, set, 6);
OBJECT_OWN_PLACE(Stage6Thrower, repeats, 7);
OBJECT_OWN_PLACE(Stage6Thrower, first, 9);
OBJECT_OWN_PLACE(Stage6Thrower, last, 10);

/* What kind $30 throws (kinds $31, $32, $BD, $70, $36, $0A and $18 by pick), and the flames, kinds $31, $32 and $33, which follow the
   slot of the object that threw them in Y. */
typedef OBJECT_OWN_VIEW {
    uint8_t pick;                       /* the pick it was thrown by; the flames' flight or list */
    uint8_t wait;                       /* the flames' frames of waiting or of life */
    uint8_t thrower;                    /* the slot of the object that threw it */
} Stage6Thrown;
OBJECT_OWN_FITS(Stage6Thrown);

/* Kind $34, the walker that leaps. */
typedef OBJECT_OWN_VIEW {
    uint8_t row;                        /* the row of the walk's speeds */
    uint8_t carried;                    /* the slot of the object it carries, 0 for none */
    uint8_t steps;                      /* steps of its walk it has left */
    uint8_t beat;                       /* frames it has run: it picks a new row when the low seven bits are 0 */
    uint8_t round;                      /* cleared when it lands */
} Stage6LeapingWalker;
OBJECT_OWN_FITS(Stage6LeapingWalker);

/* Kind $36, the stage's boss. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of a wait, counted down */
    uint8_t round_wait;                 /* the wait its round takes */
    uint8_t bounce_side;                /* the side of its bounce: picks its X speed */
    uint8_t round;                      /* rounds begun */
    uint8_t unused;
    uint8_t beat;                       /* frames: it faces the player every sixteen (it turns to the player when the low four bits are 0) */
    uint8_t wipe_step;                  /* the step of the wipe, counted on a frame */
    uint8_t pattern_step;               /* the step of its eight-step pattern, counted up */
} Stage6Boss;
OBJECT_OWN_FITS(Stage6Boss);

/* Kind $39, the boss's hand. */
typedef OBJECT_OWN_VIEW {
    uint8_t bounce;                     /* the bounce it is at (0 to 6) */
    uint8_t time;                       /* frames it lives; when it bounces: the frames it bounces for */
} Stage6Hand;
OBJECT_OWN_FITS(Stage6Hand);

/* Kind $3B, the one that chases and backs away. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t angle;                      /* the angle it moves along */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t frames;                     /* frames it backs away for */
} Stage6Chaser;
OBJECT_OWN_FITS(Stage6Chaser);

#endif
