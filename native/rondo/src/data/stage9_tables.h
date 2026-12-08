/*
 * stage9_tables.h: the tables of stage 9's objects' overlay (sector 0EB9) its own kinds read, held in data/stage9_data.h. A frame
 * list is a FrameList for object_play_list; a reader says which routine reads it.
 */
#ifndef RONDO_STAGE9_TABLES_H
#define RONDO_STAGE9_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"
#include "data/video_tables.h"

/* @routine 0EBE:611 TossThenBecome9B0EBE: the frame list its place 0 picks (0 to 3, the table at $CE4A). */
FrameList stage9_toss_list(unsigned index);

/* The chain (kind $35): its frame lists while it hangs ($C14B), at an end of its swing ($C150) and while it swings ($C16A). */
FrameList stage9_chain_hang_list(void);
FrameList stage9_chain_end_list(void);
FrameList stage9_chain_swing_list(void);

/* @routine 0EBD:000 ShatterEleven0EBD: a shard's (0 to 10) frame choice, its frames, and its speeds (the table at $C065, six bytes a
   shard, the speeds high byte first). */
typedef struct Stage9Shard {
    uint8_t choice, life;
    int16_t vx, vy;
} Stage9Shard;
Stage9Shard stage9_shard(unsigned piece);
/* @routine 0EBD:0BD FrameByWorkOrRun0EBD: a shard's frame by its choice (the table at $C0CE). */
uint8_t stage9_shard_frame(unsigned choice);

/* The hanger (kind $30, @routine 0EBD:66D LoadHanger0EBD): its frame list ($C767), and the kind it sheds when struck by a pick of
   0 to 15 ($C770). */
FrameList stage9_hanger_list(void);
uint8_t stage9_hanger_shed_kind(unsigned pick);

/* @routine 0EC0:226 LoadHopThenWalk0EC0: its X speed by its facing (0 right, 1 left; words at $DA5B) and its walking list ($DA5F). */
int16_t stage9_walker_vx(unsigned facing_left);
FrameList stage9_walker_list(void);

/* @routine 0EBD:351 LoadFromSide0EBD: its wait by its place 3 ($C420), its Y speed's high byte by its place 5 ($C424), and its frame
   list ($C417, @routine 0EBD:3C9 LoadFromSide0EBDLater). */
uint8_t stage9_side_wait(unsigned pick);
int16_t stage9_side_rise_speed(unsigned pick);   /* the whole Y speed (the table byte is its high byte, the low byte 0) */
FrameList stage9_side_list(void);

/* The rafts (kinds $23 and $43): @routine 0EBC:12C NudgeByWave0EBC's Y steps (16 words at $B94F); @routine 0EBC:0FE
   BobByTable0EBC's Y low steps (16 bytes at $B91C); @routine 0EBC:201 SwingingPlatform0EBC's amplitude and rate by the start
   argument (words at $BAB6 and $BABA). */
int16_t stage9_raft_wave_step(unsigned step);
uint8_t stage9_raft_bob_step(unsigned step);
uint16_t stage9_raft_swing_amplitude(unsigned arg);
uint16_t stage9_raft_swing_rate(unsigned arg);

/* The bell (kind $22): its rolling list ($B42C, @routine 0EBB:3FC RunBell0EBB); by its path index (0 to $13), the slope it follows
   (a word at $B61B, the Y push of @routine 0EBB:5C0 FollowSlope0EBB) and the path's place in the level where its plank ends (a word
   at $B6CF: low byte the X low, high byte the screen). */
FrameList stage9_bell_list(void);
uint16_t stage9_bell_slope(unsigned path);
uint16_t stage9_bell_path_end(unsigned path);

/* The flyer (kind $2F): its spinning list ($C52D, @routine 0EBD:635 ArcAndSpin0EBD) and its waiting list ($C56E, @routine 0EBD:619
   ListCountThenNext0EBD). */
FrameList stage9_flyer_spin_list(void);
FrameList stage9_flyer_wait_list(void);

/* The walker (kind $2C) and its rider (kind $2D). The walker: its end list ($C566, @routine 0EBD:547 ListThenResetOther0EBD), its
   place and X speed by its side (0 left, 1 right; words at $C4F2: X then speed), its Y low by a pick of 0 to 7 ($C4FA). The rider: its
   watching list ($C846), its act by the distance along X in sixteenths ($C8AD), its speeds by its facing and act (@routine 0EBE:107
   SpeedByFacingAndStep0EBE: the row by facing at $C934, then four bytes a row at $C936: X then Y speed) and its frame rising or
   falling ($C97C). */
FrameList stage9_walker_end_list(void);
uint16_t stage9_walker_side_x(unsigned side);
int16_t stage9_walker_side_vx(unsigned side);
uint8_t stage9_walker_height(unsigned pick);
FrameList stage9_rider_watch_list(void);
uint8_t stage9_rider_act(unsigned sixteenths);
int16_t stage9_rider_vx(unsigned facing_left, unsigned act);
int16_t stage9_rider_vy(unsigned facing_left, unsigned act);
uint8_t stage9_rider_frame(unsigned rising);

/* @routine 0EBB:083 LoadFrameByStep0EBB: the door's (kind $32) frame by the stage's section ($B094). */
uint8_t stage9_door_frame(unsigned section);

/* @routine 0EBE:5A4 LoadLeapByDistance0EBE: the leaper's (kind $39) X speed by its distance from the player in 32s (0 to 7; words at
   $CDDF), and its list ($CBD1, @routine 0EBE:5EF ListFall24_0EBE). */
int16_t stage9_leap_vx(unsigned band);
FrameList stage9_leap_list(void);

/* The diver (kind $38): its four spots along the top (words at $C9E7, @routine 0EBE:1AE LoadAtTopOrFace0EBE); its pacing lists
   ($CB20 with a start argument, $CB29 without), its hitbox centre by its frame less $41 (two bytes at $CB0A), its pace and turn X
   speeds' high bytes by its facing ($CB32, $CB34), its hop's Y speed's high byte by its step ($CB36), its dive's X speed's high byte
   by its frame less $41 ($CB53, @routine 0EBE:226 PacingDiver0EBE); its drift's X speed's high byte by its side ($CB84); its frame
   lists by the caller's pick 0 to 3 (words at $CB9B, @routine 0EBE:386 FaceAndAnimate0EBE); its waits by its throws' low two bits
   ($CC9A); its leap's X speed's high byte by the half of the screen it leaps to ($CCE5); and its six pieces as it bursts (eight bytes
   a piece at $CD74, of which six: its list and frames, then X and Y speeds high byte first). The ambusher (kind $44): its list ($C223). */
uint16_t stage9_diver_spot_x(unsigned spot);
FrameList stage9_diver_pace_list(bool argued);
uint8_t stage9_diver_box_dx(unsigned frame_step);
uint8_t stage9_diver_box_dy(unsigned frame_step);
int16_t stage9_diver_pace_speed(unsigned facing_left);   /* whole X speeds: the table byte is the high byte, the low byte 0 */
int16_t stage9_diver_turn_speed(unsigned facing_left);
int16_t stage9_diver_hop_speed(unsigned step);
int16_t stage9_diver_dive_speed(unsigned frame_step);
int16_t stage9_diver_drift_speed(unsigned side);
FrameList stage9_diver_list(unsigned pick);
uint8_t stage9_diver_wait(unsigned throws);
int16_t stage9_diver_leap_speed(unsigned half);
typedef struct Stage9Piece {
    uint8_t list, frames;
    int16_t vx, vy;
} Stage9Piece;
Stage9Piece stage9_diver_piece(unsigned piece);
FrameList stage9_ambusher_list(void);

/* The hopper (kind $3B): its hitbox by its frame less $45 (four bytes a row at $CE8F: X and Y offsets, half width and height); its
   watching list ($CECF); its next phase by its picks' low four bits ($CF0E); its airborne list by its hop (0 far, 1 near; words at
   $CFA7); its two resting lists ($CFD3, $CFED). */
typedef struct Stage9Box {
    uint8_t dx, dy, half_w, half_h;
} Stage9Box;
Stage9Box stage9_hopper_box(unsigned frame_step);
FrameList stage9_hopper_watch_list(void);
uint8_t stage9_hopper_phase(unsigned pick);
FrameList stage9_hopper_air_list(unsigned hop);
FrameList stage9_hopper_rest_list(unsigned which);

/* The swooper (kind $3D): its six sparks (four bytes a spark at $D146: their wait and life, then their X and Y speeds' high bytes,
   @routine 0EBF:110 StartSixAt0EBF); its frame lists by the caller's pick 0 to 4 (words at $D1B1, @routine 0EBF:19C
   FaceAndAnimate0EBF); its state by its distance sum's low four bits ($D20A); its course speeds by row (four bytes a row at $D289: X
   then Y speed); its pull toward the player by its side (words at $D36F); its speed away by its side (high byte first at $D422); its
   delays ($D426). */
typedef struct Stage9Spark {
    uint8_t wait, life;
    int16_t vx, vy;                     /* the whole speeds (the table bytes are their high bytes, the low bytes 0) */
} Stage9Spark;
Stage9Spark stage9_swooper_spark(unsigned spark);
FrameList stage9_swooper_list(unsigned pick);
uint8_t stage9_swooper_state(unsigned pick);
int16_t stage9_swooper_row_vx(unsigned row);
int16_t stage9_swooper_row_vy(unsigned row);
int16_t stage9_swooper_pull(unsigned side);
int16_t stage9_swooper_away(unsigned side);
uint8_t stage9_swooper_delay(unsigned pick);

/* The hoverer (kind $40): its speed and X by its side (four bytes a side at $DAEB: speed, then X), its Y low by a pick of 0 to 3
   ($DAF3), its list ($DB5D), its swoop's speeds by a pick of 0 to 7 (four bytes at $DB66: X then Y speed); and the falling list
   kinds $3F and $40 end with ($D9F5, @routine 0EC0:1DC FallListThenClear0EC0). */
int16_t stage9_hoverer_vx(unsigned side);
uint16_t stage9_hoverer_x(unsigned side);
uint8_t stage9_hoverer_y(unsigned pick);
FrameList stage9_hoverer_list(void);
int16_t stage9_hoverer_swoop_vx(unsigned pick);
int16_t stage9_hoverer_swoop_vy(unsigned pick);
FrameList stage9_fall_clear_list(void);

/* The riser (kind $3F): its weave's length by a pick of 0 to 3 ($D640); its X low by a pick of 0 to 7 ($D66A) and Y low by a pick of
   0 to 3 ($D672, @routine 0EBF:648 PlaceAtRandom0EBF); its drift with the scroll by the scroll's direction (words at $D695,
   @routine 0EBF:676 DriftWithScroll0EBF); its long wait by an even pick of 0 to 14 (words at $D747); its weaving list ($D757); its
   rising list ($D7A4); its walking list ($D81A); its walking speed by its facing (words at $D869); its choice after walking by a pick
   of 0 to 15 ($D8D2); its sliding speed by its facing (words at $D8E2); its spawning list ($D90E); its bounces' Y speeds (words at
   $D94A); its slide's drag by its facing (words at $D9B0). */
uint8_t stage9_riser_weave(unsigned pick);
uint8_t stage9_riser_x(unsigned pick);
uint8_t stage9_riser_y(unsigned pick);
int16_t stage9_riser_drift(unsigned scroll_left);
uint16_t stage9_riser_long_wait(unsigned pick);
FrameList stage9_riser_weave_list(void);
FrameList stage9_riser_rise_list(void);
FrameList stage9_riser_walk_list(void);
int16_t stage9_riser_walk_vx(unsigned facing_left);
uint8_t stage9_riser_choice(unsigned pick);
int16_t stage9_riser_slide_vx(unsigned facing_left);
FrameList stage9_riser_spawn_list(void);
int16_t stage9_riser_bounce_vy(unsigned bounce);
int16_t stage9_riser_drag(unsigned facing_left);

/* @routine 0EBF:006 HopBetweenSidesWithBox: the side-hopper's (kind $4B) list ($D0B8), its X by its side (words at $D0BD) and its X
   speed's change by its facing (words at $D0C1). */
FrameList stage9_side_hopper_list(void);
uint16_t stage9_side_hopper_x(unsigned side);
int16_t stage9_side_hopper_drag(unsigned facing_left);

/* The switch platform (kind $48): its stepping list ($DD25, @routine 0EC0:4BF StepOffThenWake0EC0), and the kind it releases by its
   switches ($DDF0; $FF there picks by the item in hand from $DDF4, @routine 0EC0:59F ReleaseOnStateChange0EC0). */
FrameList stage9_switch_step_list(void);
uint8_t stage9_switch_release_kind(unsigned switches);
uint8_t stage9_switch_release_by_item(unsigned holds_item_7);

/* The water's ripple columns, in the stage's bank 12 (mapped at $C000; sector 0ECB): two sets, 23 columns (kind $31, @routine 0ECB:409
   RunRipple0ECB) and 20 (kind $33, @routine 0ECB:6BA RunRippleB0ECB). By column: its point from the object (byte tables X low and
   high, Y low and high: $D4FC, $D513, $D52A, $D541; the second set's $D7AD, $D7C1, $D7D5, $D7E9), and its cell drawn pressed or
   raised (word tables naming lists of map words down the column, each list ending at a low byte $FF: $D5F6 up and $D5C8 down; the
   second set's $D825 and $D7FD). */
#define STAGE9_RIPPLE_CELLS_MAX 16u
int16_t stage9_ripple_dx(bool second_set, unsigned column);
int16_t stage9_ripple_dy(bool second_set, unsigned column);
/* The map words of column `column`'s cell (up: drawn as raised), in `out` (at most `max`), and their count; `kinds` the terrain kind of each. */
unsigned stage9_ripple_cells(bool second_set, bool up, unsigned column, uint16_t *out, uint8_t *kinds, unsigned max);

/* The message banner (kind $4A, @routine 0ECC:187 ShowMessage0ECC, in bank 12): its text's number by its start argument (the
   original's words at $DA19 named the text's place; the start argument is 0 to 3, the switches so far), the Shift-JIS pair
   at glyph `glyph` of text `text` (its high byte 0 ends the text), and where glyph `glyph` goes (words at $DB53, video word
   addresses, by the glyph in a byte of words). */
uint16_t stage9_message_text(uint8_t arg);
uint16_t stage9_message_code(unsigned text, unsigned glyph);
TileWord stage9_message_glyph_place(uint8_t glyph);

/* @routine 0EBD:78F PlayerRidesBell0EBD: its ringing list ($C780). */
FrameList stage9_ring_list(void);

/* @routine 0EBF:521 PieceWhenDue0EBF: the kind it starts by its count's low three bits (the table at $D542). */
uint8_t stage9_piece_kind(unsigned count);

#endif
