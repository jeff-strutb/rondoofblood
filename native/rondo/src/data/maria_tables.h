/*
 * maria_tables.h: Maria's tables, as typed readers.
 *
 * Maria's code and data were an overlay of 16 KB that the original loaded with scene 1 (the second character's scene). Her
 * tables are written at build time as typed arrays (data/maria_data.h, gen/maria_data.c, from tools/tablegen/gen_maria.c); the
 * rest of the game asks for a table by what it is and reads its elements. Each table's comment is the record's
 * (src/rondo/include/ram.h) and names the routine that read it. An index past a table's domain (maria_data.h says each) ends the
 * run with a message.
 *
 * Not here: the tables of handlers (words that are the addresses of routines: the state, step and kind dispatches). Native
 * code dispatches by switch on the state, step or kind; the order of those tables is listed in maria-handover-F.md.
 */
#ifndef RONDO_MARIA_TABLES_H
#define RONDO_MARIA_TABLES_H

#include <stdint.h>

/* A pair of signed pixel offsets of the point her climb probe reads from her own place: across (X) and down (Y). */
typedef struct MariaProbeOffset {
    int8_t x;
    int8_t y;
} MariaProbeOffset;

/* A hitbox: the centre's X and Y offsets (signed) and the half width and half height. */
typedef struct MariaHitbox {
    int8_t dx;
    int8_t dy;
    uint8_t half_w;
    uint8_t half_h;
} MariaHitbox;

/* A companion's place beside her: signed pixels across and down. */
typedef struct MariaSlotPlace {
    int8_t across;
    int8_t down;
} MariaSlotPlace;

/* Her tables, each by what it holds. An index past a table's domain (maria_data.h says each) is a fault (system/fault.h). */

/* Frames, states, animations, ids, masks and counts (unsigned). */
uint8_t maria_frame_sound_list(unsigned frame);               /* the list started on the player's channel, by her frame (MariaAnimationSound) */
uint8_t maria_foot_y(unsigned state);                         /* the row below her the spike check reads, by state (MariaSpikeBelow) */
uint8_t maria_hit_timer(unsigned kind);                       /* her hit timer by the hit's kind (OBJ_HIT_TAKEN bits 0-2) (MariaHitReact) */
uint8_t maria_crash_kind(unsigned item);                      /* the item crash's object kind by item (MariaCrashStart) */
uint8_t maria_crash_sound(unsigned index);                    /* the sound an item crash starts with, by its kind less $0D; 0 none (MariaCrashStart) */
uint8_t maria_item4_throw(unsigned state);                    /* item 4's throw by state: 0 animation $26, 1 animation $27, 2 none (MariaThrowItem) */
uint8_t maria_ledge_state(unsigned pose);                     /* the hold she takes on a ledge, by pose (MariaLedgePose) */
uint8_t maria_ledge_frame(unsigned pose);                     /* her frame in that hold (MariaLedgePose) */
uint8_t maria_ledge_animation(unsigned pose);                 /* her animation in that hold (MariaLedgePose) */
uint8_t maria_climb_pad_a(unsigned way);                      /* the first pad she holds to climb, by state less 5 (MariaClimbPad) */
uint8_t maria_climb_pad_b(unsigned way);                      /* the second */
uint8_t maria_climb_pad_c(unsigned way);                      /* the third, without the pad's second forced press */
uint8_t maria_climb_turn_pad_a(unsigned way);                 /* the first pad she holds to change her hold (MariaClimbPad) */
uint8_t maria_climb_turn_pad_b(unsigned way);                 /* the second */
uint8_t maria_climb_turn_pad_c(unsigned way);                 /* the third, with the pad's second forced press */
uint8_t maria_climb_turn_animation(unsigned way);             /* her animation in the new hold (MariaClimbPad) */
uint8_t maria_climb_turn_frame(unsigned way);                 /* her frame in the new hold (MariaClimbPad) */
uint8_t maria_climb_turn_facing(unsigned way);                /* her facing in the new hold (MariaClimbPad) */
uint8_t maria_climb_turn_state(unsigned way);                 /* her state in the new hold (MariaClimbPad) */
uint8_t maria_climb_low_look(unsigned way);                   /* the probe's number of states 5 and 6's look ahead (MariaClimbLowFrame) */
uint8_t maria_climb_facing(unsigned way);                     /* her facing as she goes up from a ledge (MariaClimbAcross) */
uint8_t maria_climb_turn_hold_pad(unsigned way);              /* the pad that turns her hold, by state less 5 (MariaClimbTurn) */
uint8_t maria_climb_hold_frame(unsigned high);                /* her frame in a ledge's hold, by low or high ledge (MariaClimbHold) */
uint8_t maria_climb_hold_animation(unsigned high);            /* her animation in a ledge's hold, by low or high ledge (MariaClimbHold) */
uint8_t maria_wall_push_bits(unsigned side);                  /* the push bits her wall probe tests by side (MariaWall) */
uint8_t maria_hitbox_number(unsigned frame);                  /* the hitbox's number by her frame (MariaFrame) */
uint8_t maria_slot_place_start(unsigned state);               /* the number of her state's first companion place (MariaObjectPlaceByState) */
uint8_t maria_attack_angle(unsigned facing);                  /* the angle her attack's object turns back on, by its facing (MariaAttackFall) */
uint8_t maria_object_frame_for(unsigned index);               /* an object's frame by her frame less $53 (MariaObjectFrameByPlayerFrame) */

/* Signed offsets in pixels. */
int8_t maria_ledge_nudge_x(unsigned across);                  /* what her X moves by onto the ledge ahead, by column 0's pixel across its tile (MariaLandOnMarked) */
int8_t maria_ledge_nudge_y(unsigned across);                  /* what her Y moves by onto the ledge ahead */
int8_t maria_ledge_nudge_x_behind(unsigned across);           /* what her X moves by onto the ledge behind her */
int8_t maria_ledge_nudge_y_behind(unsigned across);           /* what her Y moves by onto the ledge behind her */
int8_t maria_slide_ahead(unsigned facing);                    /* how far ahead the slide check reads, by facing (MariaSlideCheck) */
int8_t maria_column_across(unsigned column, unsigned facing); /* her probe columns' offsets across (MariaColumnOffset) */
int8_t maria_wall_reach(unsigned side);                       /* her wall probe's reach by side (MariaWall) */
int8_t maria_companion_y_offset(unsigned index);              /* a companion's Y offset from her (MariaObjectKind1) */
int8_t maria_companion_x_offset(unsigned index);              /* a companion's X offset from her (MariaObjectKind1) */
MariaProbeOffset maria_probe_offset(unsigned number);         /* the offsets of MariaReadAtOffset's point from her own, by the probe's number */
MariaHitbox maria_hitbox(unsigned number);                    /* her hitbox, by its number (MariaFrame) */
MariaSlotPlace maria_slot_place(unsigned number);             /* her companions' places beside her, by number (MariaObjectPlaceByState) */

/* Speeds and lifts: whole signed values (8.8 speeds, pixel lifts). */
int16_t maria_climb_move_speed_x(unsigned way);               /* her X speed on a ledge's step, by state less 5 (MariaClimbMove) */
int16_t maria_climb_move_speed_y(unsigned way);               /* her Y speed on a ledge's step (MariaClimbMove) */
int16_t maria_wall_lift(unsigned column);                     /* her wall probe's lift by column (MariaWall) */
int16_t maria_walk_speed(unsigned facing);                    /* her X speed by facing (MariaSpeedWalk) */
int16_t maria_fall_drift_speed(unsigned facing);              /* her X speed when the fall's drift delay ends (MariaStateFall) */
int16_t maria_slide_speed(unsigned facing);                   /* her slide's X speed (MariaSlideStart) */
int16_t maria_slide_friction(unsigned facing);                /* the slide's slowing added to her X speed each frame (MariaSlideSlow) */
int16_t maria_slide_air_speed(unsigned facing);               /* her X speed as a slide goes off a floor (MariaToSlideAir) */
int16_t maria_crawl_speed(unsigned side);                     /* her X speed crawling on a mark, right (0) or left (1) (MariaStateSlide) */
int16_t maria_item4_walk_speed(unsigned facing);              /* item 4's walking X speed (MariaItem4Walk) */
int16_t maria_object_accel_step(unsigned facing);             /* the X speed step her objects add (MariaObjectAccelerate) */

/* One step of an animation's list: how many frames to hold, then the frame to show. The first `frames` of $FF stops the animation
   and $FE starts the list over (not the FrameList form of data/frame_list.h, where 0 ends). The list ends with the record whose
   `frames` is $FF or $FE, but the original read the step at twice the step in a byte (MariaAnimationPoint), so a step carried over
   from a longer list (an animation changed without its step set back) reads on past that record. Her own lists (whose animation
   the code changes with the step kept) hold the 128 steps from their start, the bytes the original read there; her objects'
   lists, whose step never passes the record (gen_maria.c), hold the steps to it. */
#define MARIA_ANIMATION_STEPS 128u
typedef struct MariaAnimationStep {
    uint8_t frames;
    uint8_t frame;
} MariaAnimationStep;
typedef struct MariaAnimationList {
    const MariaAnimationStep *steps;            /* NULL for an animation the game never starts */
    unsigned count;                             /* her lists: 128; her objects': up to and with the $FF or $FE record */
} MariaAnimationList;

/* The list of animation `animation` (her table of lists, MariaAnimationLists), and of her objects' animation (MariaObjectAnimations,
   MariaObjectAnimationList): the same form. An animation the game never starts is a fault (system/fault.h). */
MariaAnimationList maria_animation_list(unsigned animation);
MariaAnimationList maria_object_animation_list(unsigned animation);

/* Step `at` of a list, as the original's byte indexing took it: `at` modulo 128 (a step past `count` is a fault (system/fault.h)). */
MariaAnimationStep maria_animation_step(MariaAnimationList list, unsigned at);

#endif
