/*
 * maria_tables.h: Maria's tables, as typed readers.
 *
 * Maria's code and data are an overlay of 16 KB (eight sectors) that the original loaded with scene 1 (the second
 * character's scene) and ran at $A000 to $DFFF, as Richter's lies there for scene 0 (player_tables.h). Where each table lies
 * in it is written once, in maria_tables.c; the rest of the game asks for a table by what it is and reads its elements.
 * Each table's comment is the record's (src/rondo/include/ram.h) and names the routine that read it.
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
    MT_HURT_THROW_KINDS,                  /* by the state she was hit in: 0 on the ground, 1 in the air, 2 in item 4's state (MariaHurtKindThree, MariaHurtKindFour) */
    MT_PAD_SEQUENCE_DIRECTIONS,           /* the directions of her pad sequence, by twice the step plus her facing (MariaPadSequence) */
    MT_TURN_STATES,                       /* 1 for the states that may turn at the screen's middle, by state (MariaCheckTurnWindow) */
    MT_INVINCIBLE_SCRIPTS,                /* the flashing script started at each of the invincibility's marks (MariaInvincibleTick) */
    MT_INVINCIBLE_MARKS,                  /* the invincibility timer's values that start a flashing script (MariaInvincibleTick) */
    MT_PROBE_OFFSETS,                     /* the X and Y offsets of MariaReadAtOffset's point from her own: pairs by the offset */
    MT_ITEM_SECOND_COSTS,                 /* the hearts a second thrown item asks, by item (MariaUseItem) */
    MT_ITEM_THROW_COSTS,                  /* the hearts a thrown item costs, by item (MariaUseItem) */
    MT_ITEM_THROW_LISTS,                  /* the sound list a thrown item's first use starts, by item (MariaUseItem) */
    MT_ITEM_THROW_SCRIPTS,                /* the script a thrown item's first use starts, by item (MariaUseItem) */
    MT_ITEM_COSTS,                        /* the hearts her item crash costs, by item (MariaTryItemCrash, MariaCheckItemHearts) */
    MT_ITEM_CRASH_LISTS,                  /* the sound list her item crash starts, by item (MariaTryItemCrash) */
    MT_ITEM_CRASH_SCRIPTS,                /* the script her item crash starts, by item (MariaTryItemCrash) */
    MT_COLUMN_OFFSETS,                    /* her probe columns' offsets across, by column and facing (MariaColumnOffset) */
    MT_WALL_REACH,                        /* her wall probe's reach by side (MariaWall) */
    MT_WALL_LIFT,                         /* her wall probe's lift by column (MariaWall) */
    MT_WALL_LIFT_HIGH,                    /* her wall probe's high lift by column (MariaWall) */
    MT_WALL_PUSH_BITS,                    /* the push bits her wall probe tests by side (MariaWall) */
    MT_ANIMATION_SOUNDS,                  /* the list started on the player's channel, by animation (MariaAnimationSound) */
    MT_ANIMATION_HITBOX_INDEX,            /* hitbox index by animation (MariaFrame) */
    MT_ANIMATION_HITBOX,                  /* her hitboxes, four bytes each: X and Y offsets, half width and half height (MariaFrame) */
    MT_COMPANION_Y_OFFSETS,                /* a companion's Y offset from her by OBJ_WORK_E (its slot less one and bit 1 of the frame tick) (MariaObjectKind1) */
    MT_COMPANION_X_OFFSETS,                /* a companion's X offset from her by OBJ_WORK_E (MariaObjectKind1) */
    MT_SLOT_PLACES,                       /* her companions' places beside her: X and Y offset pairs (MariaObjectPlaceByState) */
    MT_SLOT_PLACE_BY_STATE,               /* the first pair in MariaSlotPlaces by her state (MariaObjectPlaceByState) */
    MT_ATTACK_ANGLES,                     /* the angle her attack's object turns back on, by its facing (MariaAttackFall) */
    MT_KIND2_WALL_AHEAD,                  /* how far across kind 2 reads for a wall, by facing: $0C, -$0C (MariaKind2Walk) */
    MT_KIND2_DROP_AHEAD,                  /* how far across kind 2 reads for bit 1 in state 2, by facing (MariaKind2Walk2) */
    MT_KIND2_FLOOR_AHEAD,                 /* how far across kind 2 reads for its floor in state 2, by facing (MariaKind2Walk2) */
    MT_KIND2_STEP_AHEAD,                  /* how far across kind 2 reads for bit 1 on the step, by facing (MariaKind2State5) */
    MT_ITEM3_ANGLES,                      /* item 3's first angle by facing (MariaItem3Start) */
    MT_ITEM3_TURNS,                       /* item 3's angle turns by facing: two for its flight, two for its rush (MariaItem3Fly, MariaItem3Rush) */
    MT_PIECE_FACINGS,                     /* item 6's pieces' facing by slot less 6 (MariaItem6Piece) */
    MT_PIECE_VY_LO,                       /* item 6's pieces' Y speed low bytes by slot less 6 (MariaItem6Piece) */
    MT_PIECE_VY_HI,                       /* item 6's pieces' Y speed high bytes by slot less 6 (MariaItem6Piece) */
    MT_PIECE_VX,                          /* item 6's pieces' X speed entries by slot less 6 (MariaItem6Piece) */
    MT_ITEM8_ADDS,                        /* a byte item 8 adds to $80 and leaves unused, by slot less 5 (MariaItem8) */
    MT_ITEM8_TIMERS,                      /* item 8's objects' delay by slot less 5 (MariaItem8) */
    MT_ITEM8_ANGLES,                      /* item 8's objects' first angle by slot less 5 (MariaItem8) */
    MT_ITEM8_ANIMATIONS,                  /* item 8's objects' animation by slot less 5 (MariaItem8) */
    MT_CRASH1_SOUNDS,                     /* the sound crash kind 1's object enters with, by the way it moves: $39 right, $38 left (MariaCrash1Enter) */
    MT_FRAME_BY_PLAYER_FRAME,             /* an object's frame by her frame less $53 (MariaObjectFrameByPlayerFrame) */
    MT_CRASH0_PIECE_FRAMES,               /* the frames of crash kind 0's pieces, four (MariaCrash0Piece) */
    MT_KIND15_START_PLACES,               /* kind 15's X and Y low bytes at its start facing right, a pair by slot less 5 (MariaKind15Start) */
    MT_KIND15_RIDE_SPEEDS_HI,             /* kind 15's X speed high byte added as it rides, by facing (MariaKind15Ride) */
    MT_KIND15_START_PLACES_LEFT,          /* kind 15's X and Y low bytes at its start facing left (MariaKind15Start) */
    MT_KIND15_RAIN_PLACES,                /* the place of a kind 11 piece from kind 15: X low and high, Y low and high, four bytes by OBJ_RAIN_COUNT's low bits (MariaKind15Rain) */
    MT_KIND19_TARGETS_X,                  /* the X low byte each kind 19 object aims at, by slot less 5 (MariaObjectAimAtPlace) */
    MT_KIND19_TARGETS_Y,                  /* the Y low byte each kind 19 object aims at and stops past, by slot less 5 (MariaObjectAimAtPlace, MariaKind19Aim) */
    MT_KIND19_ANIMATIONS,                 /* each kind 19 object's animation at its start, by slot less 5 (MariaKind19Start) */
    MT_KIND19_WAITS,                      /* each kind 19 object's wait once it has arrived, by slot less 5 (MariaKind19Aim) */
    MT_KIND23_SPEEDS_Y_LO,                 /* kind 23's Y speed low byte at its start, by slot less 6 (MariaKind23) */
    MT_KIND23_SPEEDS_Y_HI,                 /* kind 23's Y speed high byte at its start, by slot less 6 (MariaKind23) */
    MT_KIND23_SPEEDS_X_LO,                 /* kind 23's X speed low byte at its start, by slot less 6 (MariaKind23) */
    MT_KIND23_SPEEDS_X_HI,                 /* kind 23's X speed high byte at its start, by slot less 6 (MariaKind23) */
    MT_BYTE_TABLES,
    /* words */
    MT_WALK_SPEEDS = 0x100,                       /* her X speed by facing, two words (MariaSpeedWalk) */
    MT_AIR_TURN_SPEEDS,                   /* X speed words by facing after a turn in the air: $FF50, $00B0 (MariaAirTurn) */
    MT_TURN_SPEEDS,                       /* her walking X speed words by facing after a press: $00B0, $FF50 (MariaTurnOnPress) */
    MT_FALL_DRIFT_SPEEDS,                 /* her X speed when the fall's drift delay ends, by facing: $0040, $FFC0 (MariaStateFall) */
    MT_SLIDE_SPEEDS,                      /* her slide's X speed by facing, two words: $02C0, $FD40 (MariaSlideStart) */
    MT_SLIDE_FRICTION,                    /* the slide's slowing added to her X speed each frame, by facing: $FFE0, $0020 (MariaSlideSlow) */
    MT_SLIDE_AIR_SPEEDS,                  /* her X speed as a slide goes off a floor, by facing (MariaToSlideAir) */
    MT_CRAWL_SPEEDS,                      /* her X speed crawling on a mark, right or left: $0080, $FF80 (MariaStateSlide) */
    MT_THROW_SPEEDS_X,                    /* X speed words of a kind 3 throw by OBJ_KNOCK_RIGHT: $FD80, $0280 (MariaHurtKindThree) */
    MT_THROWN_LAND_SPEEDS_X,              /* X speed words as a throw lands, by OBJ_KNOCK_RIGHT: $FE00, $0200 (MariaHurtThrown) */
    MT_KNOCK_SPEEDS,                      /* X speed words of the knock by OBJ_KNOCK_RIGHT: $FF00, $0100 (MariaKnockSpeedX) */
    MT_ITEM4_WALK_SPEEDS,                 /* item 4's walking X speed by facing: $0050, $FFB0 (MariaItem4Walk) */
    MT_OBJECT_SPEEDS_Y,                   /* the Y speed words her objects take by entry (MariaSetVelocityYFromTable) */
    MT_OBJECT_SPEEDS_X,                   /* the X speed words her objects take by entry (MariaSetVelocityXFromTable) */
    MT_OBJECT_ACCEL_STEPS,                /* the X speed step words her objects add by facing: $FFD0, $0030 (MariaObjectAccelerate) */
    MT_PIECE_SPEEDS_X,                    /* the X speed of each of the four pieces of kind 9, a word by slot less 5 (MariaObjectKind9) */
    MT_CRASH1_SIDES,                      /* the X words crash kind 1's object enters at, by facing: $FFE0, $0120 (MariaCrash1Enter) */
    MT_CRASH0_PIECE_PLACES,               /* sixteen places of four bytes for crash kind 0's pieces: Y word, X word (MariaCrash0Drop) */
    MT_KIND15_START_SPEEDS_X,             /* kind 15's X speed words at its start, by slot less 5 (MariaKind15Start) */
    MT_KIND15_START_SPEEDS_Y,             /* kind 15's Y speed words at its start, by slot less 5 (MariaKind15Start) */
    MT_KIND24_SPEEDS,                     /* kind 24's X and Y speed words at its start, four bytes by slot less 11 (MariaKind24) */
    MT_WORD_TABLES
} MariaTable;

/* Element `index` of a table of bytes or of words (the enum says which). */
uint8_t maria_table8(MariaTable table, unsigned index);
uint16_t maria_table16(MariaTable table, unsigned index);

/* The list of animation `animation` (her table of lists, MariaAnimationLists): pairs of (frames, frame); the first byte $FF
   stops it and $FE starts it over. Valid until the next call. */
const uint8_t *maria_animation_list(unsigned animation);

/* The animation list of her objects, by their animation number (MariaObjectAnimations, MariaObjectAnimationList): the same
   form. Valid until the next call. */
const uint8_t *maria_object_animation_list(unsigned animation);

/* For the readers of other data/ files, and for a table of the overlay not named above: Maria's overlay's 16 KB as the
   original ran it, and the address it ran its first byte at ($A000). A table lies at its run address less `*base`. */
const uint8_t *maria_overlay_image(unsigned *base);

#endif
