/*
 * stage12s_kinds.c: stage 12's secret route's own smaller kinds (the overlay at sector 13F9), written from the overlay's bytes on the
 * disc: a timed cry, a spewer of thrown items, the room's door, a follower and scatterers of slot $10, an after-image, and the twins'
 * glowing core.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage12s_tables.h"
#include "math/math.h"
#include "object/item_views.h"
#include "object/stage12s.h"
#include "player/player.h"
#include "system/channels.h"
#include "system/progress.h"
#include "system/tile_script.h"

/* A state past the last entry of the routine's jump table (the original runs the bytes after the table): the run stops. */
static void stop_unhandled(const char *routine, unsigned state, unsigned last)
{
    fprintf(stderr, "rondo: %s: state %u has no handler (the table has entries up to %u)\n", routine, state, last);
    exit(1);
}

#define LEAD_SLOT 0x10u                 /* the boss whose place, facing and frame these follow */
#define TWIN_A_SLOT 0x11u
#define TWIN_B_SLOT 0x12u
#define DOOR_PARTNER_SLOT 0x50u
#define KIND_THROWN 0x9A
#define SCRIPT_KIND 1

static uint8_t angle_to_player(unsigned slot)
{
    const Object *o = &g.objects[slot];
    const Object *p = &g.objects[PLAYER_SLOT];

    return angle_between(object_px_x(o), object_px_y(o), object_px_x(p), object_px_y(p));
}

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 */
} Stage12sCry;
OBJECT_OWN_FITS(Stage12sCry);

/* @routine 13FD:46A, @routine 12DF:038 RandomTimerC0, @routine 12DF:03B TimerFromA_C0: its next wait, $C0 or more at random. */
static void cry_wait(Stage12sCry *c)
{
    c->wait = (uint8_t)(next_random(&g.random) | 0xC0u);
}

/* @routine 13FD:458 TimedCry13FD: kind $21. Its record; a first wait of $C0 (for Maria $C0 or more at random); then, outside the
   section's first entry, at each wait's end script $89 in slot 5 and sound $4F; every frame list 0 to 7 by the scroll's X on channel
   4 (kind 3).
   @routine 12DF:026 RunTimerThenStep12DF
   @routine 12DF:041 CountToSound12DF */
void stage12s_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sCry *c = OBJECT_OWN(Stage12sCry, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->state == 1) {
        o->state++;
        if (g.character != 0)
            cry_wait(c);
        else
            c->wait = 0xC0;
        return;
    }
    if (g.section_entry == 0 && --c->wait == 0) {
        script_slot_start(5, SCRIPT_KIND, 0x89);
        sound_play(0x4F);
        cry_wait(c);
    }
    list_channel_start(4, LIST_KIND_COPIES, (uint8_t)((scroll_px_in_screen(g.scroll_x[0]) >> 1) & 0x07u));
}

typedef OBJECT_OWN_VIEW {
    uint8_t direction;                  /* place 0: counts its steps */
} Stage12sSpewer;
OBJECT_OWN_FITS(Stage12sSpewer);

/* @routine 13FA:636 SpewAndSettle13FA: kind $22. Its record; then it steps round a star, a thrown item (kind $9A, number 1, a random
   row) at each point into every free slot from $30; with none free it becomes an item (kind $88) from its start at the level's X
   $020C, Y $A8, still. */
void stage12s_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sSpewer *s = OBJECT_OWN(Stage12sSpewer, o);
    uint16_t x;
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    for (;;) {
        unsigned direction = s->direction & 7u;

        o->vx = stage12s_spew_step_x(direction);
        o->vy = stage12s_spew_step_y(direction);
        object_apply_velocity(slot);
        s->direction++;
        to = object_find_free(0x30, 0x40);
        if (to < 0)
            break;
        object_start_at_place(KIND_THROWN, slot, (unsigned)to);
        THROWN_NUMBER(&g.objects[to]) = 1;
        THROWN_ROW(&g.objects[to]) = (uint8_t)(next_random(&g.random) & 0x07u);
    }
    o->kind = 0x88;
    o->state = 0;
    o->vx = 0;
    o->vy = 0;
    x = (uint16_t)(0x020Cu - scroll_level_x(0));
    object_set_px_x(o, x);
    /* the original writes the Y's low byte alone (calls_b33.c:125 SpewAndSettle13FA) */
    object_set_px_y_in_screen(o, 0xA8);
}

/* @routine 13FB:13D JumpByStateTable13FB13D: kind $24, the room's door. Its record and tile script 5; past the scroll's fourth
   screen the player's pad held 3 frames (nothing) and the start pose 2, it bars him (a $10 by $26 block); when slot $50 reaches
   state 3, tile script 6 and it is recorded; then it falls ($10 a frame), still barring him.
   @routine 13FB:155 DrawScript5At13FB155
   @routine 12DA:736 LoadThenDraw5_12DA
   @routine 12DA:740 ArenaStartOnScreen3_12DA */
void stage12s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        draw_tile_script(o, 5, 0);
        break;
    case 1:                             /* @routine 13FB:15F */
        if (g.x_hi_screen[0] < 3)
            break;
        player_force_pad(3, 0);
        g.start_pose = 2;
        (void)object_contact_with_player(slot, 0x10, 0x26);     /* @routine 13FA:235 (ContactWithPlayer, byte for byte) */
        if (g.objects[DOOR_PARTNER_SLOT].state < 3)
            break;
        draw_tile_script(o, 6, 0);
        (void)record_object_event(slot);
        o->state++;
        break;
    case 2:                             /* @routine 13FB:192 */
        (void)object_contact_with_player(slot, 0x10, 0x26);
        o->vy = (int16_t)(o->vy + 0x10);
        object_apply_velocity_y(slot);
        break;
    default:
        stop_unhandled("stage12s_kind_24 (JumpByStateTable13FB13D, table $B14F)", o->state, 2);
    }
}

/* @routine 13FC:12A FollowSlot16UntilLow13FC: kind $3D. Its record at frame $7B; then at slot $10's place until it is at Y $A8 or
   lower on the first screen, where it goes. */
void stage12s_kind_3d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = 0x7B;
        return;
    }
    object_copy_place(LEAD_SLOT, slot);
    /* Y screen 0 and the Y low byte $A8 or more (the reference tests y_hi == 0 and y_lo >= $A8): the whole pixel $00A8 to $00FF */
    if (object_px_y(o) >= 0x00A8u && object_px_y(o) < 0x0100u)
        object_clear(slot);
}

/* @routine 13FC:14D LoadScatter13FC: kind $3E. Its record; armed, a step by slot $10's facing and 32 down; a random step (up to 16
   either way, 16 to 32 up), a random rise; then its list rising, and it goes at the list's end.
   @routine 13FC:1A8 ListMoveY13FC */
void stage12s_kind_3e(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        if (o->start_arg != 0) {
            o->vx = stage12s_scatter_step_x(g.objects[LEAD_SLOT].facing_left);
            o->vy = 0x2000;
            object_apply_velocity(slot);
        }
        o->vx = (int16_t)(((int)(next_random(&g.random) & 0x1Fu) - 0x10) * 256);
        o->vy = (int16_t)(((int)(next_random(&g.random) & 0x0Fu) - 0x20) * 256);
        object_apply_velocity(slot);
        o->vy = stage12s_scatter_vy(next_random(&g.random) & 0x03u);
        o->anim_step = 0;
        o->anim_timer = 0;
        return;
    }
    if (object_play_list(slot, stage12s_scatter_list()) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity_y(slot);
}

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* place 0 */
} Stage12sImage;
OBJECT_OWN_FITS(Stage12sImage);

/* @routine 13FD:289 AfterImage13FD: kind $41. Its record, $18 frames; every fourth it takes slot $10's facing and frame, between
   them it shows nothing; then it goes. */
void stage12s_kind_41(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sImage *im = OBJECT_OWN(Stage12sImage, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        im->count = 0x18;
        return;
    }
    if (--im->count == 0) {
        object_clear(slot);
        return;
    }
    o->frame = 0;
    if ((im->count & 0x03u) != 0)
        return;
    o->facing_left = g.objects[LEAD_SLOT].facing_left;
    o->frame = g.objects[LEAD_SLOT].frame;
}

/* @routine 13FD:3F2: its glow (raster stage 0 or 3 by its phase's top bit, the phase on 4), and it grows $80 a frame to $18. */
static void core_glow(Stage12sCore *c)
{
    c->phase = (uint8_t)(c->phase + 4u);
    g.raster_stage = stage12s_glow_raster((c->phase >> 7) & 1u);
    if (c->size < 0x1800u)
        c->size = (uint16_t)(c->size + 0x0080u);
}

/* @routine 13FD:39D: it flies on its angle at $01C0, turning 8 at a time toward the point 48 down at the player's X. */
static void core_seek_above(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sCore *c = OBJECT_OWN(Stage12sCore, o);
    const Object *p = &g.objects[PLAYER_SLOT];
    uint8_t target;

    object_set_velocity_from_angle(o, c->angle, 0x01C0);
    object_apply_velocity(slot);
    target = angle_between(object_px_x(o), object_px_y(o), object_px_x(p), 0x0030);
    c->angle = (uint8_t)(turn_angle_toward(c->angle, target, 8) & 0xF8u);
}

/* @routine 13FD:2B6 JumpByStateTable13FD2B6: kind $42, the twins' core. Its record (armed: to its seeking at once, else at Y $70);
   with both twins (slots $11 and $12) at their substate 9 it chases the player for $0140 frames, swelling (sound $46 at each
   swell), then goes; or with both at substate 2 it seeks above the player, then glows for $80 frames and falls glowing to Y $BC,
   where it goes. */
void stage12s_kind_42(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sCore *c = OBJECT_OWN(Stage12sCore, o);

    switch (o->state) {
    case 0:                             /* @routine 13FD:2D4 */
        (void)object_load_record(slot);
        if (o->start_arg != 0) {
            o->state = 3;
            break;
        }
        object_set_px_y(o, 0x0070);     /* the reference writes both y_hi (0) and y_lo ($70): calls_b4.c:408-409 */
        break;
    case 1:                             /* @routine 13FD:2EB */
        if (g.objects[TWIN_A_SLOT].substate != 9 || g.objects[TWIN_B_SLOT].substate != 9)
            break;
        c->angle = angle_to_player(slot);
        c->count = 0x0140;
        o->state++;
        break;
    case 2:                             /* @routine 13FD:30D */
        object_set_velocity_from_angle(o, c->angle, 0x01C0);
        object_apply_velocity(slot);
        c->angle = turn_angle_toward(c->angle, angle_to_player(slot), 1);
        if (--c->count == 0) {
            object_clear(slot);
            break;
        }
        c->phase = (uint8_t)(c->phase + 4u);
        c->size = (uint16_t)(scale_by_sine(c->swell, 0x0A00) + 0x0B00u);
        if (c->swell >= 0xFEu)          /* the swell wraps past $FF with this step */
            sound_play(0x46);
        c->swell = (uint8_t)(c->swell + 2u);
        break;
    case 3:                             /* @routine 13FD:37E */
        core_seek_above(slot);
        if (g.objects[TWIN_A_SLOT].substate != 2 || g.objects[TWIN_B_SLOT].substate != 2)
            break;
        c->count = 0x0080;
        o->state++;
        break;
    case 4:                             /* @routine 13FD:3D5 */
        core_glow(c);
        if (--c->count == 0)
            o->state++;
        break;
    case 5:                             /* @routine 13FD:420 */
        core_glow(c);
        o->vy = (int16_t)(o->vy + 0x0C);
        object_apply_velocity_y(slot);
        /* the original compares the Y's low byte alone (calls_b7.c:460 SwingFallToBC_13FD: y_lo < $BC) */
        if (object_px_y_in_screen(o) < 0xBC)
            break;
        g.raster_stage = 0;
        object_clear(slot);
        break;
    default:
        stop_unhandled("stage12s_kind_42 (JumpByStateTable13FD2B6, table $C2C8)", o->state, 5);
    }
}
