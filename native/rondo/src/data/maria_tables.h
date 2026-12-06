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

/* The tables of Maria's overlay. An element is a byte or a 16-bit word (low byte first), as the group says; an index counts
   elements. */
typedef enum MariaTable {
    /* bytes */
    MT_FOOT_Y_BY_STATE,                    /* the row below her the spike check reads, by state (MariaSpikeBelow) */
    MT_HIT_TIMERS,                        /* her hit timer by the hit's kind (OBJ_HIT_TAKEN bits 0-2) (MariaHitReact) */
    MT_CRASH_KINDS,                       /* the item crash's object kind by item (zField93) (MariaCrashStart) */
    MT_CRASH_SOUNDS,                      /* the sound an item crash starts with, by its kind less $0D; 0 none (MariaCrashStart) */
    MT_ITEM4_BY_STATE,                    /* item 4's throw by state: 0 animation $26, 1 animation $27, 2 none (MariaThrowItem) */
    MT_LEDGE_STATES,                      /* the hold she takes on a ledge from a jump, by facing, plus 2 for the ledge behind her: states 5, 8, 7, 6 (MariaLedgePose) */
    MT_LEDGE_FRAMES,                      /* her frame in that hold (MariaLedgePose) */
    MT_LEDGE_ANIMATIONS,                  /* her OBJ_ANIMATION in that hold (MariaLedgePose) */
    MT_LEDGE_NUDGE_X,                     /* what her X moves by onto the ledge ahead, by column 0's pixel across its tile (MariaLandOnMarked) */
    MT_LEDGE_NUDGE_Y,                     /* what her Y moves by onto the ledge ahead, by the same pixel (MariaLandOnMarked) */
    MT_LEDGE_NUDGE_X_BEHIND,               /* what her X moves by onto the ledge behind her, by the same pixel (MariaLandOnMarked) */
    MT_LEDGE_NUDGE_Y_BEHIND,               /* what her Y moves by onto the ledge behind her, by the same pixel (MariaLandOnMarked) */
    MT_CLIMB_MOVE_SPEEDS,                 /* her X and Y speed high bytes on a ledge's step, by state less 5 doubled (MariaClimbMove) */
    MT_CLIMB_PADS_A,                      /* the first pad she holds to climb, by state less 5 (MariaClimbPad) */
    MT_CLIMB_PADS_B,                      /* the second (MariaClimbPad) */
    MT_CLIMB_PADS_C,                      /* the third, without the pad's second forced press (MariaClimbPad) */
    MT_CLIMB_TURN_PADS_A,                 /* the first pad she holds to change her hold, by state less 5 (MariaClimbPad) */
    MT_CLIMB_TURN_PADS_B,                 /* the second (MariaClimbPad) */
    MT_CLIMB_TURN_PADS_C,                 /* the third, with the pad's second forced press (MariaClimbPad) */
    MT_CLIMB_TURN_ANIMATIONS,             /* her OBJ_ANIMATION in the new hold (MariaClimbPad) */
    MT_CLIMB_TURN_FRAMES,                 /* her frame in the new hold (MariaClimbPad) */
    MT_CLIMB_TURN_FACINGS,                /* her facing in the new hold (MariaClimbPad) */
    MT_CLIMB_TURN_STATES,                 /* her state in the new hold (MariaClimbPad) */
    MT_CLIMB_LOW_LOOKS,                   /* the MariaReadAtOffset offset of states 5 and 6's look ahead (MariaClimbLowFrame) */
    MT_CLIMB_FACINGS,                     /* her facing as she goes up from a ledge, by state less 5 or 7 (MariaClimbAcross) */
    MT_CLIMB_TURN_PADS,                   /* the pad that turns her hold, by state less 5 (MariaClimbTurn) */
    MT_CLIMB_FRAMES,                      /* her frame in a ledge's hold, by low or high ledge (MariaClimbHold) */
    MT_CLIMB_WORK,                        /* her OBJ_WORK_A in a ledge's hold, by low or high ledge (MariaClimbHold) */
    MT_SLIDE_AHEAD,                       /* how far ahead the slide check reads, by facing: 7, -7 (MariaSlideCheck) */
    MT_PROBE_OFFSETS,                     /* the X and Y offsets of MariaReadAtOffset's point from her own: pairs by the offset */
    MT_COLUMN_OFFSETS,                    /* her probe columns' offsets across, by column and facing (MariaColumnOffset) */
    MT_WALL_REACH,                        /* her wall probe's reach by side (MariaWall) */
    MT_WALL_PUSH_BITS,                    /* the push bits her wall probe tests by side (MariaWall) */
    MT_ANIMATION_SOUNDS,                  /* the list started on the player's channel, by animation (MariaAnimationSound) */
    MT_ANIMATION_HITBOX_INDEX,            /* hitbox index by animation (MariaFrame) */
    MT_ANIMATION_HITBOX,                  /* her hitboxes, four bytes each: X and Y offsets, half width and half height (MariaFrame) */
    MT_COMPANION_Y_OFFSETS,                /* a companion's Y offset from her by OBJ_WORK_E (its slot less one and bit 1 of the frame tick) (MariaObjectKind1) */
    MT_COMPANION_X_OFFSETS,                /* a companion's X offset from her by OBJ_WORK_E (MariaObjectKind1) */
    MT_SLOT_PLACES,                       /* her companions' places beside her: X and Y offset pairs (MariaObjectPlaceByState) */
    MT_SLOT_PLACE_BY_STATE,               /* the first pair in MariaSlotPlaces by her state (MariaObjectPlaceByState) */
    MT_ATTACK_ANGLES,                     /* the angle her attack's object turns back on, by its facing (MariaAttackFall) */
    MT_FRAME_BY_PLAYER_FRAME,             /* an object's frame by her frame less $53 (MariaObjectFrameByPlayerFrame) */
    MT_BYTE_TABLES,
    /* words */
    MT_WALK_SPEEDS = 0x100,                       /* her X speed by facing, two words (MariaSpeedWalk) */
    MT_FALL_DRIFT_SPEEDS,                 /* her X speed when the fall's drift delay ends, by facing: $0040, $FFC0 (MariaStateFall) */
    MT_SLIDE_SPEEDS,                      /* her slide's X speed by facing, two words: $02C0, $FD40 (MariaSlideStart) */
    MT_SLIDE_FRICTION,                    /* the slide's slowing added to her X speed each frame, by facing: $FFE0, $0020 (MariaSlideSlow) */
    MT_SLIDE_AIR_SPEEDS,                  /* her X speed as a slide goes off a floor, by facing (MariaToSlideAir) */
    MT_CRAWL_SPEEDS,                      /* her X speed crawling on a mark, right or left: $0080, $FF80 (MariaStateSlide) */
    MT_ITEM4_WALK_SPEEDS,                 /* item 4's walking X speed by facing: $0050, $FFB0 (MariaItem4Walk) */
    MT_OBJECT_ACCEL_STEPS,                /* the X speed step words her objects add by facing: $FFD0, $0030 (MariaObjectAccelerate) */
    MT_WALL_LIFTS,                        /* her wall probe's lift (16 bits) by column (MariaWall: MariaWallLift and MariaWallLiftHigh as one) */
    MT_WORD_TABLES
} MariaTable;

/* Element `index` of a table of bytes or of words (the enum says which). */
uint8_t maria_table8(MariaTable table, unsigned index);
uint16_t maria_table16(MariaTable table, unsigned index);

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
   MariaObjectAnimationList): the same form. An animation the game never starts ends the run with a message. */
MariaAnimationList maria_animation_list(unsigned animation);
MariaAnimationList maria_object_animation_list(unsigned animation);

/* Step `at` of a list, as the original's byte indexing took it: `at` modulo 128 (a step past `count` ends the run with a message). */
MariaAnimationStep maria_animation_step(MariaAnimationList list, unsigned at);

#endif
