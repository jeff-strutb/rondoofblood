/*
 * stage3s_kinds.c: stage 3's secret route's smaller kinds (the record's sectors 072B and 072D), written from the overlay's bytes on
 * the disc: kind $21 the list and script starter, kinds $27 and $28 the drifting blocks, kinds $29 and $2A the pieces that ride on
 * the block eight slots before them and carry the player, kind $2B the thing that breaks into three pieces, kind $2C a still object,
 * kind $2D the falling debris and kind $2E the spark.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage3s_tables.h"
#include "math/math.h"
#include "object/stage3s.h"
#include "system/channels.h"
#include "system/progress.h"

/*
 * @routine 072D:09F StartScriptsAndLists
 * WHAT IT DOES: Kind $21. In state 0 starts script $91 in script slot 4 and loads its record. Then each frame list channel 4 plays
 * list $AE plus the low nibble of the scroll's Y.
 */
void stage3s_kind_21(unsigned slot)
{
    if (g.objects[slot].state == 0) {
        script_slot_start(4, 1, 0x91);
        (void)object_load_record(slot);
        return;
    }
    list_channel_start(4, LIST_KIND_ONCE, (uint8_t)((scroll_px_in_screen(g.scroll_y[0]) & 0x0Fu) + 0xAEu));
}

/* ---- kinds $27 and $28: the drifting blocks ---- */

/* @routine 072B:153 WrapVerticalDrift: above the screen past Y -$80 it comes back below at Y $1xx; below past $180 it goes back
   above. */
static void wrap_vertical(Object *o)
{
    int y = object_px_y_signed(o);    /* the whole pixel, signed */

    /* the original (ref enemies_stage06_temp.c WrapVerticalDrift): Y screen $FF with a low byte under $80 (pixels -256 to -129) goes
       to screen 1 and Y screen 1 with a low byte over $80 (pixels 385 to 511) goes to screen $FF: two screens of 256 pixels */
    if (y >= -0x100 && y < -0x80)
        object_set_px_y(o, (uint16_t)(y + 0x200));
    else if (y > 0x180 && y < 0x200)
        object_set_px_y(o, (uint16_t)(y - 0x200));
}

static void drift_block(unsigned slot, uint8_t frame, uint16_t start_y, int16_t vy)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = frame;
        object_set_px_y(o, start_y);
        o->vy = vy;
        return;
    }
    object_apply_velocity_y(slot);      /* @routine 072B:14C MoveAndWrapDriftA, 072B:1AA MoveAndWrapDriftB */
    wrap_vertical(o);
}

/* @routine 072B:11B RisingDriftBlock: kind $27, frame $12, at the Y its start argument picks, rising at half a pixel a frame. */
void stage3s_kind_27(unsigned slot)
{
    drift_block(slot, 0x12, stage3s_rising_block_y(g.objects[slot].start_arg), (int16_t)0xFF80);
}

/* @routine 072B:179 LevelDriftBlock: kind $28, frame $13, falling at half a pixel a frame. */
void stage3s_kind_28(unsigned slot)
{
    drift_block(slot, 0x13, stage3s_level_block_y(g.objects[slot].start_arg), 0x0080);
}

/* ---- kinds $29 and $2A: the pieces that ride a block and carry the player ---- */

#define PARENT_BEFORE 8u                /* the block it rides is this many slots before it */
#define CARRY_WIDTH 0x14
#define CARRY_HEIGHT 0x1D
#define PUSHED_ON_TOP 0x21u             /* player_push bits 0 and 5 */
#define KIND_DRIP 0xAD

/* The player stands on it: pushed by its Y speed. */
static bool carry_player(unsigned slot)
{
    if (!object_contact_with_player(slot, CARRY_WIDTH, CARRY_HEIGHT))
        return false;
    g.player_push |= PUSHED_ON_TOP;
    g.push_y = g.objects[slot].vy;
    return true;
}

/* @routine 072B:208 DropPieceEvery32: every 32 frames a kind $AD at its place in a free slot from $30. */
static void drop_every_32(unsigned slot)
{
    int to;

    if ((g.wave_counter & 0x1Fu) != 0)
        return;
    to = object_find_free(0x30u, 0x40u);
    if (to < 0)
        return;
    object_start_at_place(KIND_DRIP, slot, (unsigned)to);
}

/*
 * @routine 072B:1B1 JumpByStateTable072B1B1, 072B:1C9 StartRisingPiece, 072B:1DC StepPieceOnParent, 072B:219 FallingPieceStep
 * WHAT IT DOES: Kind $29. Its record, a Y speed of -1/2 and frame $14. Then, playing its list and dropping a kind $AD every 32
 * frames, it rides the block eight slots before it until the player stands on it; then it moves by its own speed, carrying the player,
 * and goes back to riding once he steps off.
 */
void stage3s_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->vy = (int16_t)0xFF80;
        o->frame = 0x14;
        break;
    case 1:
        (void)object_play_list(slot, stage3s_rising_piece_list());
        drop_every_32(slot);
        object_copy_place(slot - PARENT_BEFORE, slot);
        if (object_contact_with_player(slot, CARRY_WIDTH, CARRY_HEIGHT))
            o->state++;
        break;
    case 2:
        (void)object_play_list(slot, stage3s_rising_piece_list());
        drop_every_32(slot);
        object_apply_velocity_y(slot);
        if (!carry_player(slot))
            o->state--;
        break;
    default:     /* the original's table at $B1C3 has the three states (ref enemies_l6_tables.c:417) */
        fprintf(stderr, "rondo: stage3s_kind_29: state %u is past the last (2)\n", (unsigned)o->state);
        exit(1);
    }
}

/*
 * @routine 072B:24C JumpByStateTable072B24C, 072B:264 StartLevelPiece, 072B:277 FollowParentUntilTouched, 072B:290 FallingPieceMove
 * WHAT IT DOES: Kind $2A. Its record, a Y speed of 1/2 and frame $15. Then it rides the block eight slots before it until the player
 * stands on it; then it moves by its own speed, carrying the player, and goes back to riding once he steps off.
 */
void stage3s_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->vy = 0x0080;
        o->frame = 0x15;
        break;
    case 1:
        object_copy_place(slot - PARENT_BEFORE, slot);
        if (object_contact_with_player(slot, CARRY_WIDTH, CARRY_HEIGHT))
            o->state++;
        break;
    case 2:
        object_apply_velocity_y(slot);
        if (!carry_player(slot))
            o->state--;
        break;
    default:     /* the original's table at $B25E has the three states (ref enemies_l6_tables.c:448) */
        fprintf(stderr, "rondo: stage3s_kind_2a: state %u is past the last (2)\n", (unsigned)o->state);
        exit(1);
    }
}

/* ---- kind $2B: breaks into pieces ---- */

#define PIECE_FIRST_SLOT 0x3Du
#define PIECE_END_SLOT 0x40u
#define KIND_BREAK_PIECE 0x84
#define BREAK_SOUND 0x19
#define KIND_AFTER_BREAK 0x9C

/*
 * @routine 072B:2B5 BreakIntoPieces
 * WHAT IT DOES: Kind $2B. In state 0 loads its record. Struck by a hit of 5 or more: records its event, empties slots $3D to $3F and
 * starts a kind $84 at its place in each with that piece's speeds, plays sound $19, bursts into debris and becomes a kind $9C in
 * state 0.
 */
void stage3s_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->hit_taken < 5)
        return;
    (void)record_object_event(slot);
    for (unsigned to = PIECE_FIRST_SLOT, n = 0; to < PIECE_END_SLOT; to++, n++) {
        Object *piece = &g.objects[to];

        object_clear(to);
        object_start_at_place(KIND_BREAK_PIECE, slot, to);
        piece->vx = stage3s_break_vx(n);
        piece->vy = stage3s_break_vy(n);
    }
    sound_play(BREAK_SOUND);
    start_debris_burst(slot, 1);
    o->kind = KIND_AFTER_BREAK;
    o->state = 0;
}

/* @routine 072B:31B StartOnFirstState: kind $2C. In state 0 loads its record; nothing else. */
void stage3s_kind_2c(unsigned slot)
{
    if (g.objects[slot].state == 0)
        (void)object_load_record(slot);
}

/*
 * @routine 072B:324 FallingDebris
 * WHAT IT DOES: Kind $2D. In state 0 loads its record at frame $19 or $1A at random. Then it falls (no limit) and moves down; off the
 * first screen down it is cleared.
 */
void stage3s_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = (uint8_t)(0x19u + (next_random(&g.random) & 0x01u));
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity_y(slot);
    if (object_y_screen(o) != 0)
        object_clear(slot);
}

/*
 * @routine 072D:039 SparkFromSlot10_072D
 * WHAT IT DOES: Kind $2E. In state 0 loads its record, takes slot $10's flip bits, is moved once by a random X step (-8 to 7) and
 * 32 up, and is left at a Y speed of 2. In later states the original's code returns at once (its branch lands on the RTS before the
 * code that follows it).
 */
void stage3s_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->sprite_flip = g.objects[0x10].sprite_flip;
    o->vx = (int16_t)(((int)(next_random(&g.random) & 0x0Fu) - 8) * 0x100);   /* whole: started in an emptied slot (object_find_free, object.h), the fractions are 0 */
    o->vy = -0x2000;
    object_apply_velocity(slot);
    o->vx = 0;
    o->vy = 0x0200;
}
