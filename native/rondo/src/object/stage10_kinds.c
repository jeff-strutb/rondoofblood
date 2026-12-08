/*
 * stage10_kinds.c: stage 10's smaller own kinds (the objects' overlay at sector 1019), written from the reference C (src/rondo:
 * stage0a_objects_c.c, enemies_l8_st26.c, calls_b17.c, calls_b15.c, calls_b.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio.h"
#include "data/stage10_tables.h"
#include "data/system_tables.h"
#include "math/math.h"
#include "object/stage10.h"
#include "object/stage2.h"
#include "object/terrain_grid.h"
#include "player/player.h"
#include "system/channels.h"
#include "system/progress.h"
#include "system/tile_script.h"

#define PICTURE_SPRITES 0x06

/*
 * @routine 101F:2BB StartWithFrameFromArg101F
 * WHAT IT DOES: Kind $20. In state 0 its record, its start argument as its frame, sprite set 6.
 * WAITS: no.
 */
void stage10_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->frame = o->start_arg;
    o->sprite_set = PICTURE_SPRITES;
}

/*
 * @routine 101F:199 LoadRecordFrameFromKind
 * WHAT IT DOES: Kind $26. A new object loads its record and takes its start argument as its frame.
 * WAITS: no.
 */
void stage10_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->frame = o->start_arg;
}

#define TRIGGER_HALF_H 0x04

/*
 * @routine 101F:649 TriggerWithHalfHeight4_101F
 * WHAT IT DOES: Kind $29. The stage's object that waits for a hit (the stage overlay's $8AFC, stage 2's kind $28), its box's half
 * height 4.
 * WAITS: no.
 */
void stage10_kind_29(unsigned slot)
{
    stage2_kind_28(slot);
    g.objects[slot].hitbox_half_h = TRIGGER_HALF_H;
}

#define WAKE_LIST 0x83
#define WAKE_LIST_CHANNEL 6u
#define WAKE_SCRIPT 0x87
#define WAKE_SCRIPT_SLOT 5u
#define KIND_AWAKE 0x80u                /* its kind's bit 7: the table's index wraps it to the same handler */

/*
 * @routine 101F:166 WakeOnRoute101F
 * WHAT IT DOES: Kind $2B. Its record. In state 1, once a way out is asked for and the water camera's wave is still, its kind takes
 * bit 7 and it goes on, starting list $83 on channel 6 and script $87 in slot 5. Each frame from state 1 the wave's phase is 0.
 * WAITS: no.
 */
void stage10_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->state == 1) {
        if (!exit_route_asked(g.exit_route))
            return;
        if (g.camera_wave_phase != 0)
            return;
        o->kind |= KIND_AWAKE;
        o->state++;
        list_channel_start(WAKE_LIST_CHANNEL, LIST_KIND_ONCE, WAKE_LIST);
        script_slot_start(WAKE_SCRIPT_SLOT, 1, WAKE_SCRIPT);
    }
    g.camera_wave_phase = 0;
}

#define KEEP_FLIP 0xC0
#define KEEP_BYTES 0x40u

/*
 * @routine 101F:14A KeepArgsThenClear101F
 * WHAT IT DOES: Kind $35. With a start argument the player's sprite flip is $C0; $40 terrain attributes (page 1, from $7E00 in the original) take
 * its start argument; it records its event and goes.
 * WAITS: no.
 */
void stage10_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->start_arg != 0)
        g.objects[PLAYER_SLOT].sprite_flip = KEEP_FLIP;
    {
        uint8_t values[KEEP_BYTES];

        memset(values, o->start_arg, sizeof values);
        terrain_rewrite(TERRAIN_REWRITE_STAGE10_KEEP, values, KEEP_BYTES);
    }
    (void)record_object_event(slot);
    object_clear(slot);
}

#define FINAL_LIST 0x88
#define FINAL_SCRIPT 0x82

/*
 * @routine 101F:652 ChannelScriptThenClear101F
 * WHAT IT DOES: Kind $46. Once kind $47 has flagged it ($2092 set), or in sub-mode 0: list $88 on channel 6, script $82 in slot 5,
 * and it goes.
 * WAITS: no.
 */
void stage10_kind_46(unsigned slot)
{
    if (g.boss_beaten == 0 && g.game_sub_mode != 0)
        return;
    list_channel_start(WAKE_LIST_CHANNEL, LIST_KIND_ONCE, FINAL_LIST);
    script_slot_start(WAKE_SCRIPT_SLOT, 1, FINAL_SCRIPT);
    object_clear(slot);
}

/*
 * @routine 101F:66E ClearAndFlag101F
 * WHAT IT DOES: Kind $47. $2092 is 1 (kind $46's flag) and it goes.
 * WAITS: no.
 */
void stage10_kind_47(unsigned slot)
{
    g.boss_beaten = 0x01;
    object_clear(slot);
}

/* Kind $2A's own state: the bursts left, then the frames of the scatter (the original's columns $34B8 and $3510). */
typedef OBJECT_OWN_VIEW {
    uint8_t bursts_left;
    uint8_t scatter_frames;
} Stage10BurstOwn;
OBJECT_OWN_FITS(Stage10BurstOwn);

#define BURST_HITS 0x10
#define BURST_DAMAGING_HIT 0x05
#define BURST_HIT_SOUND 0x10
#define BURST_SOUND 0x4E
#define BURST_DEBRIS_TIMER 1
#define BURST_INVULN 0x18
#define BURST_MAP_ROW 6u                /* the stage's screen map entry the burst sets (the original's buffer byte 98) */
#define BURST_MAP_COLUMN 2u
#define BURST_VRAM_VALUE 0x13
#define BURST_PIECE_KIND 0x9E
#define BURST_SCATTER_FRAMES 0x50
#define BURST_PIECE_EVERY 0x0F          /* a piece on each count of 16 */
#define PIECE_SLOTS_FIRST 0x50          /* FindFreeSlotFrom50: slots $50 to $53 */
#define PIECE_SLOTS_END 0x54
#define BECOME_VX 0x0100
#define BECOME_VY (-0x0500)             /* BurstAfterHitsThenBecomeKind101F writes vy_hi $FB, vy_lo 0 */
#define BECOME_INVULN 0x16

/* A jolt of the random move: the byte's low five bits less $10, -16 to 15. */
static int jolt(void)
{
    return (int)(next_random(&g.random) & 0x1Fu) - 0x10;
}

/* A piece of the burst (kind $9E) started at the object's place in a free slot from $50; its slot, or -1. */
static int burst_piece(unsigned slot)
{
    int other = object_find_free(PIECE_SLOTS_FIRST, PIECE_SLOTS_END);

    if (other >= 0)
        object_start_at_place(BURST_PIECE_KIND, slot, (unsigned)other);
    return other;
}

/*
 * @routine 101F:1A8 BurstAfterHitsThenBecomeKind101F
 * WHAT IT DOES: Kind $2A. State 0: its record, 16 bursts left. State 1: on each damaging hit, sound $10, a jolt by a random move and
 * back, a debris burst (timer 1) and $18 frames safe; when the bursts run out, tile script 0, $13 in the stage VRAM buffer's byte 98,
 * its event recorded, sound $4E, a piece (kind $9E) at its place in a free slot from $50, $50 frames of scatter and the next state.
 * State 2: each 16th frame of the scatter, sound $4E and a piece moved a random -16 to 15 pixels each way from its place; when the
 * scatter ends with a piece started, it becomes the kind the table gives by $2092 (which counts on) in state 0, moving right 1 and up
 * 5 pixels a frame, $16 frames safe.
 * HOW: The jolt sets only the velocities' high bytes and negates them; the scatter's count is tested before the piece is looked for,
 * and a frame with no free slot returns before the end is tested.
 * WAITS: no.
 */
void stage10_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10BurstOwn *own = OBJECT_OWN(Stage10BurstOwn, o);
    int other;

    if (o->state == 0) {
        (void)object_load_record(slot);
        own->bursts_left = BURST_HITS;
        return;
    }
    if (o->state == 1) {
        if (o->hit_taken < BURST_DAMAGING_HIT)
            return;
        sound_play(BURST_HIT_SOUND);
        /* Kind $2A never moves by speed except in these jolts, which set both whole parts (low bytes 0 since the stream emptied the
           slot): so each speed is the whole value, and negating the whole part is negating the whole value. */
        o->vx = (int16_t)(jolt() * 256);
        o->vy = (int16_t)(jolt() * 256);
        object_apply_velocity(slot);
        start_debris_burst(slot, BURST_DEBRIS_TIMER);
        object_negate_velocity_x(slot);
        object_negate_velocity_y(slot);
        object_apply_velocity(slot);
        o->invuln_timer = BURST_INVULN;
        if (--own->bursts_left != 0)
            return;
        draw_tile_script(o, 0, 0);
        g.screen_map[BURST_MAP_ROW][BURST_MAP_COLUMN] = BURST_VRAM_VALUE;
        terrain_screen_set(BURST_MAP_ROW, BURST_MAP_COLUMN, BURST_VRAM_VALUE);
        (void)record_object_event(slot);
        sound_play(BURST_SOUND);
        if (burst_piece(slot) < 0)
            return;
        own->scatter_frames = BURST_SCATTER_FRAMES;
        o->state++;
        return;
    }
    own->scatter_frames--;
    if ((own->scatter_frames & BURST_PIECE_EVERY) != 0)
        return;
    sound_play(BURST_SOUND);
    other = burst_piece(slot);
    if (other < 0)
        return;
    {
        Object *piece = &g.objects[other];
        int dx = jolt();
        int dy = jolt();

        object_set_px_x(piece, (uint16_t)(object_px_x(piece) + dx));
        object_set_px_y(piece, (uint16_t)(object_px_y(piece) + dy));
    }
    if (own->scatter_frames != 0)
        return;
    o->kind = stage10_burst_next_kind(g.boss_beaten);
    g.boss_beaten++;
    o->state = 0;
    o->vx = BECOME_VX;
    o->vy = BECOME_VY;
    o->invuln_timer = BECOME_INVULN;
}

/* Kind $3B's own state: the frames the player has stood in place, its shifts made, its first tile script (the original's columns
   $34B8, $3510 and $3568). Its neighbours in the row of blocks (the slots either side) are kind $3B too and keep the same view. */
typedef OBJECT_OWN_VIEW {
    uint8_t held_frames;
    uint8_t shifts;
    uint8_t first_script;
} Stage10ShiftOwn;
OBJECT_OWN_FITS(Stage10ShiftOwn);

#define SHIFT_LEFT_EDGE (-0x40)         /* an X from -$40 on is near enough to draw */
#define SHIFT_NEAR_Y 0x10
#define SHIFT_NEAR_X_FROM 0x46
#define SHIFT_NEAR_X_TO 0x52
#define SHIFT_PLAYER_STATE 1
#define SHIFT_HOLD 0x10
#define SHIFT_ROW_SCRIPT 0x0F
#define SHIFT_SPEED_RIGHT 0x0800        /* the whole 8.8 speed: 8 pixels a frame (the reference writes vx_hi $08) */
#define SHIFT_SPEED_LEFT (-0x0800)      /* -8 pixels a frame (vx_hi $F8) */
#define SHIFT_FLAG_LIMIT 0x04           /* $208F bit 2: the right-hand block may make the most shifts */
#define SHIFT_ROW_MOST 2

static Stage10ShiftOwn *shift_own(unsigned slot)
{
    if (slot >= OBJECT_SLOTS) {
        /* the neighbours of a shifting block are the slots next to it (slot - 1 .. slot + 2): one past the table is no object */
        fprintf(stderr, "rondo: stage10 shift block: slot %u is past the object table (%u slots)\n", slot, (unsigned)OBJECT_SLOTS);
        exit(1);
    }
    return OBJECT_OWN(Stage10ShiftOwn, &g.objects[slot]);
}

/* @routine 101F:047's tile script: item first_script plus shifts. */
static void shift_draw(unsigned slot)
{
    Stage10ShiftOwn *own = shift_own(slot);

    draw_tile_script(&g.objects[slot], (uint8_t)(own->first_script + own->shifts), 0);
}

/*
 * @routine 101F:047 ShiftAwayFromPlayer101F
 * WHAT IT DOES: Kind $3B, a block of a row that slides away from the player. State 0: its record, one shift counted, its first tile
 * script from the table by its start argument, and tile script first + 1 drawn. State 1, with its X from -$40 on: its tile script
 * (first + shifts) drawn; then, while it is on the side of the player its start argument names, under $10 pixels from him in Y,
 * $46 to $51 in X, and he is in state 1, it counts the frames, and at the 16th: with start argument 0, while its shifts are under
 * the table's limit by the count of the block before it (the most when bit 2 of $208F is set), it and the next two blocks count a
 * shift, move right 8 pixels and (it and the next) step their states on; with start argument 1, while it has shifts left, it and
 * the next block count one back, it and the blocks either side move left 8, it and the one before step on, and the one before counts
 * one back and moves too only while the next is in state 0 or 1. Any test that fails, and the 16th frame, clear the count. State 2:
 * tile script $0F (start argument 0) and its own, and back to state 1.
 * WAITS: no.
 */
void stage10_kind_3b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10ShiftOwn *own = shift_own(slot);
    ObjectDistance d;

    if (o->state == 0) {
        (void)object_load_record(slot);
        own->shifts++;
        own->first_script = stage10_shift_first_script(o->start_arg);
        draw_tile_script(o, (uint8_t)(own->first_script + 1), 0);
        return;
    }
    if (o->state != 1) {
        if (o->start_arg == 0)
            draw_tile_script(o, SHIFT_ROW_SCRIPT, 0);
        shift_draw(slot);
        o->state--;
        return;
    }
    if (object_px_x_signed(o) < SHIFT_LEFT_EDGE)
        return;
    shift_draw(slot);
    if (object_left_of_player(slot) != o->start_arg) {
        own->held_frames = 0;
        return;
    }
    d = object_distance_y(slot);
    if (d.distance >= SHIFT_NEAR_Y) {
        own->held_frames = 0;
        return;
    }
    d = object_distance_x(slot);
    if (d.distance < SHIFT_NEAR_X_FROM || d.distance >= SHIFT_NEAR_X_TO || g.objects[PLAYER_SLOT].state != SHIFT_PLAYER_STATE) {
        own->held_frames = 0;
        return;
    }
    if (++own->held_frames != SHIFT_HOLD)
        return;
    if (o->start_arg != 0) {
        if (own->shifts != 0) {
            own->shifts--;
            shift_own(slot + 1)->shifts--;
            o->vx = SHIFT_SPEED_LEFT;         /* kind $3B only ever sets this byte, in a slot the stream emptied: its low byte is 0 */
            g.objects[slot - 1].vx = SHIFT_SPEED_LEFT;
            g.objects[slot + 1].vx = SHIFT_SPEED_LEFT;
            o->state++;
            g.objects[slot - 1].state++;
            if (g.objects[slot + 1].state >= 2) {
                object_apply_velocity_x(slot);
            } else {
                shift_own(slot - 1)->shifts--;
                object_apply_velocity_x(slot - 1);
                object_apply_velocity_x(slot);
                object_apply_velocity_x(slot + 1);
            }
        }
    } else {
        unsigned row = shift_own(slot - 1)->held_frames;

        if (g.pieces_broken & SHIFT_FLAG_LIMIT)
            row = SHIFT_ROW_MOST;
        if (own->shifts < stage10_shift_limit(row)) {
            own->shifts++;
            shift_own(slot + 1)->shifts++;
            shift_own(slot + 2)->shifts++;
            o->vx = SHIFT_SPEED_RIGHT;
            g.objects[slot + 1].vx = SHIFT_SPEED_RIGHT;
            g.objects[slot + 2].vx = SHIFT_SPEED_RIGHT;
            o->state++;
            g.objects[slot + 1].state++;
            object_apply_velocity_x(slot);
            object_apply_velocity_x(slot + 1);
            object_apply_velocity_x(slot + 2);
        }
    }
    own->held_frames = 0;
}
