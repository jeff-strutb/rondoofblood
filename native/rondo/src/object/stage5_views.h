/*
 * stage5_views.h: the own state of zStage 5's object kinds that more than one file of the stage reads or writes: one typed view a
 * kind, its fields typed whole values (a value the original split over two places is one native field). Each name below is the
 * view's field for the kinds' code. A kind's view used by one file only is in that file.
 */
#ifndef RONDO_OBJECT_STAGE5_VIEWS_H
#define RONDO_OBJECT_STAGE5_VIEWS_H

#include "object/object.h"

/* ---- kind $26: the mark that leads a group ---- */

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
#define GROUP_LISTS(o) (OBJECT_OWN(Stage5GroupMark, o)->lists)
#define GROUP_PHASE(o) (OBJECT_OWN(Stage5GroupMark, o)->phase)
#define GROUP_SIDE(o) (OBJECT_OWN(Stage5GroupMark, o)->side)
#define GROUP_PHASE_WAIT(o) (OBJECT_OWN(Stage5GroupMark, o)->phase_wait)
#define GROUP_FIRST(o) (OBJECT_OWN(Stage5GroupMark, o)->first)
#define GROUP_LAST(o) (OBJECT_OWN(Stage5GroupMark, o)->last)
static inline uint16_t object_group_timer(Object *o) { return OBJECT_OWN(Stage5GroupMark, o)->timer; }
static inline void object_set_group_timer(Object *o, uint16_t timer) { OBJECT_OWN(Stage5GroupMark, o)->timer = timer; }
static inline uint16_t object_group_angle_wait(Object *o) { return OBJECT_OWN(Stage5GroupMark, o)->angle_wait; }
static inline void object_set_group_angle_wait(Object *o, uint16_t wait) { OBJECT_OWN(Stage5GroupMark, o)->angle_wait = wait; }

/* ---- kinds $28 and $29: what the mark's toss starts: the sideways shot and what it throws ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* the count the toss carried; kind $29: its picture and list (the sprite set is this plus 3) */
    uint8_t wait;                       /* kind $28: frames to its next state; kind $29: frames it lives */
    uint8_t parent;                     /* the slot of the object that started it, which it follows in Y */
} Stage5Tossed;
OBJECT_OWN_FITS(Stage5Tossed);
#define PARENT_SLOT(o) (OBJECT_OWN(Stage5Tossed, o)->parent)
#define TOSSED_COUNT(o) (OBJECT_OWN(Stage5Tossed, o)->count)
#define SIDEWAYS_WAIT(o) (OBJECT_OWN(Stage5Tossed, o)->wait)
#define EXPIRE_PICK(o) (OBJECT_OWN(Stage5Tossed, o)->count)
#define EXPIRE_WAIT(o) (OBJECT_OWN(Stage5Tossed, o)->wait)

/* ---- kind $2A: the counting walker ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of its walk, wait or spring away */
    uint8_t frames;                     /* frames it has run (the same place in kind $2C's view) */
    uint8_t row;                        /* the row of the speed table it takes (a nibble) */
    uint8_t rise_height;                /* the height (whole pixels) its chase rises to */
    uint8_t facing;                     /* the facing it kept when it sprang away */
} Stage5Counter;
OBJECT_OWN_FITS(Stage5Counter);
#define COUNTER_WAIT(o) (OBJECT_OWN(Stage5Counter, o)->wait)
#define COUNTER_ROW(o) (OBJECT_OWN(Stage5Counter, o)->row)
#define COUNTER_RISE_HEIGHT(o) (OBJECT_OWN(Stage5Counter, o)->rise_height)
#define COUNTER_FACING(o) (OBJECT_OWN(Stage5Counter, o)->facing)

/* ---- kind $2B: the piece that orbits ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames before it moves on a state */
    uint8_t count;                      /* frames to its last state */
    uint8_t angle;                      /* the angle it moves along */
} Stage5Orbiter;
OBJECT_OWN_FITS(Stage5Orbiter);
#define ORBIT_WAIT(o) (OBJECT_OWN(Stage5Orbiter, o)->wait)
#define ORBIT_COUNT(o) (OBJECT_OWN(Stage5Orbiter, o)->count)
#define ORBIT_ANGLE(o) (OBJECT_OWN(Stage5Orbiter, o)->angle)

/* ---- kind $2C: the walker that slashes and hops ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of its pause, or its turn at random */
    uint8_t frames;                     /* frames it has run (the same place in kind $2A's view) */
    uint8_t side;                       /* the side it faces, or faces away from; the player's side in a hop */
    uint8_t phases;                     /* phases stepped, counted on (its low two bits pick the pause) */
    uint8_t hop_wait;                   /* frames of its landing or hop */
    uint8_t slash_ended;                /* 1 once its slash has ended (it can then be hurt) */
} Stage5Slasher;
OBJECT_OWN_FITS(Stage5Slasher);
#define WALKER_WAIT(o) (OBJECT_OWN(Stage5Slasher, o)->wait)
#define WALKER_SIDE(o) (OBJECT_OWN(Stage5Slasher, o)->side)
#define WALKER_PHASES(o) (OBJECT_OWN(Stage5Slasher, o)->phases)
#define WALKER_HOP_WAIT(o) (OBJECT_OWN(Stage5Slasher, o)->hop_wait)
#define WALKER_SLASH_ENDED(o) (OBJECT_OWN(Stage5Slasher, o)->slash_ended)

/* ---- kinds $2A and $2C: the frames they have run (the same place in both views) ---- */

#define FRAME_COUNT(o) (OBJECT_OWN(Stage5Counter, o)->frames)

/* ---- kind $2E: the pale enemy ---- */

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
#define PALE_FRAMES(o) (OBJECT_OWN(Stage5Pale, o)->frames)
#define PALE_ANGLE(o) (OBJECT_OWN(Stage5Pale, o)->angle)
#define PALE_AIM_ROW(o) (OBJECT_OWN(Stage5Pale, o)->aim_row)
#define PALE_SPARK_COUNT(o) (OBJECT_OWN(Stage5Pale, o)->spark_count)
#define PALE_TURN_COUNT(o) (OBJECT_OWN(Stage5Pale, o)->turn_count)
#define PALE_WAIT(o) (OBJECT_OWN(Stage5Pale, o)->wait)
#define PALE_HELD_SLOT(o) (OBJECT_OWN(Stage5Pale, o)->held_slot)
static inline uint16_t object_pale_speed(Object *o) { return OBJECT_OWN(Stage5Pale, o)->speed; }
static inline void object_set_pale_speed(Object *o, uint16_t speed) { OBJECT_OWN(Stage5Pale, o)->speed = speed; }

/* ---- kind $34, a piece the walker bursts into, and kind $35, the walker's slash ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t face;                       /* kind $34: the pick of its frame; kind $35: the walker's frame it was thrown at */
    uint8_t life;                       /* frames it lives */
} Stage5Shed;
OBJECT_OWN_FITS(Stage5Shed);
#define BURST_PIECE_FACE(o) (OBJECT_OWN(Stage5Shed, o)->face)
#define BURST_PIECE_LIFE(o) (OBJECT_OWN(Stage5Shed, o)->life)
#define SLASH_SHOT_FRAME(o) (OBJECT_OWN(Stage5Shed, o)->face)
#define SLASH_SHOT_LIFE(o) (OBJECT_OWN(Stage5Shed, o)->life)

/* ---- kinds $38 and $3C, the carrier (kind $3C uses its count alone): one view of the carrier's own state, shared by stage5_c.c and stage5_d.c ---- */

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
