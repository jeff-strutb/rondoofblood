/*
 * stage1_end.c: stage 1's kinds $2B and $2D (the overlay at sector 0259), written from the overlay's bytes on the disc: the
 * stage's closing figures, and a flyer that falls burning.
 */
#include <stdbool.h>
#include <stdint.h>

#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage1_end_tables.h"
#include "object/object.h"
#include "player/player.h"
#include "system/channels.h"
#include "system/pad.h"

#define FIGURE_LEAD 4                   /* the figure whose scripts and waits close the stage */
#define KIND_BURNING 0x2F
#define KIND_TRAIL 0x30
#define TRAIL_SLOT 0x19u

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 */
    uint8_t rounds;                     /* place 1 */
} Stage1Figure;
OBJECT_OWN_FITS(Stage1Figure);

/*
 * @routine 025B:36F (the stage's close)
 * WHAT IT DOES: Kind $2B, a figure of stage 1's close (start argument 0 to 4). Every frame the player is held (his pad $40 for $10
 * frames, frame 0) and the stage's fade runs. Its record at its place with its step and wait; it moves until the wait ends; the
 * lead (argument 4) then starts script $82 in slot 5 and, after five rounds of its wait (or at once on RUN), fades the CD and runs
 * scripts $81, $82 and $83 (kind 2) $50 and $80 frames apart; then the stage's step 3 and its way out $83.
 * WAITS: no.
 */
void stage1_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage1Figure *f = OBJECT_OWN(Stage1Figure, o);
    unsigned arg = o->start_arg;

    player_force_pad(0x10, 0x40);       /* @routine 025A:722 */
    g.objects[PLAYER_SLOT].frame = 0;
    g.fade_active = 1;
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->frame = (uint8_t)(arg + 0x1Eu);
        object_set_px_x(o, stage1_figure_x(arg));   /* the whole pixel; the fraction stays: the place was copied from a slot 0 to 4 (player) */
        object_set_px_y(o, stage1_figure_y(arg));
        o->vx = stage1_figure_vx(arg);  /* whole: the figure is started in an emptied slot (stage1_sequence.c state_0) and its state 0 */
        o->vy = stage1_figure_vy(arg);  /* runs once, nothing wrote the fractions before */
        f->wait = stage1_figure_wait(arg);
        break;
    case 1:                             /* @routine 025B:3B3 */
        object_apply_velocity(slot);
        if (--f->wait != 0)
            break;
        if (arg == FIGURE_LEAD)
            script_slot_start(5, 1, 0x82);
        o->state++;
        f->rounds = 5;
        break;
    case 2:                             /* @routine 025B:3D7 (its waits 025B:446 and 025B:441 return from it while they run) */
        if (arg != FIGURE_LEAD)
            break;
        if ((pad_pressed(0) & PAD_RUN) == 0) {
            if (--f->wait != 0)
                break;
            if (--f->rounds != 0)
                break;
        }
        music_fade(MUSIC_FADE_CD_SHORT);
        script_slot_start(5, 2, 0x81);
        f->wait = 0x50;
        o->state++;
        break;
    case 3:                             /* @routine 025B:405 */
        if (--f->wait != 0)
            break;
        script_slot_start(5, 2, 0x82);
        o->state++;
        f->wait = 0x80;
        break;
    case 4:                             /* @routine 025B:41D */
        if (--f->wait != 0)
            break;
        script_slot_start(5, 2, 0x83);
        o->state++;
        f->wait = 0x80;
        break;
    default:                            /* @routine 025B:435: the original's last branch, taken by every state past 4 (stage00_objects_a.c:98 FlyInAndAnnounce025B; nothing raises the state past 5) */
        if (--f->wait != 0)
            break;
        g.sub_step = 3;
        g.exit_route = exit_route_arrived_number(3);
        break;
    }
}

/* @routine 025C:797: every fourth count a trail (kind $30) in a free slot from $20. */
static void trail(unsigned slot)
{
    int to;

    if ((g.wave_counter & 0x03u) != 0)
        return;
    to = object_find_free(0x20, 0x40);
    if (to >= 0)
        object_start_at_place(KIND_TRAIL, slot, (unsigned)to);
}

/* @routine 025C:7ED: at the counts its table names (of 64), a burning piece (kind $2F, sound $18) with its step in a free slot from
   $20. */
static void shed(unsigned slot)
{
    uint8_t now = (uint8_t)(g.wave_counter & 0x3Fu);
    Object *p;
    int to;

    for (unsigned n = 0; n < 8; n++) {
        if (now != stage1_flyer_shed_count(n))
            continue;
        to = object_find_free(0x20, 0x40);
        if (to < 0)
            return;
        object_start_at_place(KIND_BURNING, slot, (unsigned)to);
        sound_play(0x18);
        p = &g.objects[to];
        p->vx = stage1_flyer_shed_vx(n);    /* whole: object_find_free emptied the slot, the fractions are 0 */
        p->vy = stage1_flyer_shed_vy(n);
        object_apply_velocity((unsigned)to);
        return;
    }
}

/*
 * @routine 025C:6B9
 * @routine 025C:6D6 StartScriptByWaveBit
 * WHAT IT DOES: Kind $2D, a flyer. Every frame script $8F or $90 (by the count) in slot 4. Its record (sound $1C); at slot $19's
 * place its entry list, then away at angle $68, speed 4, hittable; it flies leaving a trail; dead it falls, slowing along X and
 * shedding burning pieces.
 * WAITS: no.
 */
void stage1_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];

    script_slot_start(4, 1, (uint8_t)((g.wave_counter & 0x01u) + 0x8Fu));
    switch (o->state) {
    case 0:                             /* @routine 025C:6E5 */
        (void)object_load_record(slot);
        sound_play(0x1C);
        break;
    case 1:                             /* @routine 025C:6EE */
        object_copy_place(TRAIL_SLOT, slot);
        if (object_play_list(slot, stage1_flyer_list(S1F_LIST_ENTER)) != FRAME_LIST_ENDED)
            break;
        object_set_velocity_from_angle(o, 0x68, 0x0400);
        o->hitbox_on = 2;
        o->state++;
        break;
    case 2:                             /* @routine 025C:757 */
        (void)object_play_list(slot, stage1_flyer_list(S1F_LIST_FLY));
        object_apply_velocity(slot);
        trail(slot);
        if ((o->hit_status & 0x80u) == 0)
            break;
        o->vx = 0x00C0;
        o->vy = (int16_t)0xFD00;
        o->hitbox_on = 0;
        o->anim_step = 0;
        o->anim_timer = 0;
        o->state++;
        break;
    case 3:                             /* @routine 025C:7A8 (the last state: nothing raises it) */
        (void)object_play_list(slot, stage1_flyer_list(S1F_LIST_FALL));
        o->vx = (int16_t)(o->vx - 8);
        o->vy = (int16_t)(o->vy + 0x20);
        object_apply_velocity(slot);
        shed(slot);
        break;
    default:
        fprintf(stderr, "rondo: stage1_kind_2d: state %u is outside 0 to 3\n", (unsigned)(o->state));
        exit(1);
    }
}
