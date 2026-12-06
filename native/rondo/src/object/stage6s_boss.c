/*
 * stage6s_boss.c: stage 6's secret route's boss, kind $24 in slot $10 (the record's BossFrameRoutinesB, sectors 0B4B and 0B4C),
 * written from the overlay's bytes on the disc ($B556 to $BF0B). It wakes in steps, then walks, leaps, breathes fire (kind $25 in slot
 * $51), charges and stomps, slams the floor (marking the map, sending leapers, kind $27), jabs and swipes; a hard hit staggers it; dead
 * it staggers, topples and collapses throwing pieces, and becomes its remains (kind $30).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "data/stage6s_tables.h"
#include "math/math.h"
#include "object/item_views.h"
#include "object/stage6s.h"
#include "system/channels.h"
#include "system/tile_script.h"
#include "video/video.h"

#define FLAME_SLOT 0x51u
#define FREE_FIRST_SLOT 0x20u
#define FREE_END_SLOT 0x40u
#define STATE_STRUCK 0x0E
#define STATE_DEAD 0x0F
#define HIT_ON 2
#define LAND_Y 0x98
#define WALL_BIT 0x02u                  /* tile_hit: a wall */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t count;
    uint8_t walk_dir;
    uint8_t walks;                      /* walks made: picks the next walk's length */
    uint8_t frames;                     /* counts every frame */
    uint8_t shows_hitbox;               /* place 5: its frames start lists, and its hitbox follower shows (Stage6sBossShared) */
    uint8_t wake_step;
    uint8_t struck;                     /* times struck (and, dying, its bounces) */
} Stage6sBoss;
OBJECT_OWN_FITS(Stage6sBoss);

static Stage6sBoss *own(unsigned slot)
{
    return OBJECT_OWN(Stage6sBoss, &g.objects[slot]);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static FrameStep step_list(unsigned slot, Stage6sBossList list)
{
    return object_play_list(slot, stage6s_boss_list(list));
}

/* Whether the columns its last terrain lookup read on the side it moves to hold a wall. */
static bool wall_ahead(const Object *o)
{
    unsigned side = o->vx < 0 ? 0u : 2u;

    return ((g.tile_hit[side] | g.tile_hit[side + 1u]) & WALL_BIT) != 0;
}

/* @routine 0B4B:77C: it falls (its terrain probed); at Y $98 it stands there: true. */
static bool fall_to_floor(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_probe_terrain(0x22, slot, 4, PROBE_LOOK_PLAIN);
    object_apply_velocity(slot);
    object_apply_gravity(slot);
    if (object_px_y_in_screen(o) < LAND_Y)
        return false;
    /* only the pixel's low byte is set: the screen of its Y is the stream's place and may differ (live) */
    object_set_px_y(o, (uint16_t)((object_px_y(o) & 0xFF00u) | LAND_Y));
    return true;
}

/* @routine 0B4B:7CC: a step along X; into a wall it steps back: true. */
static bool step_x(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity_x(slot);
    (void)object_probe_terrain(0x02, slot, 4, PROBE_LOOK_PLAIN);
    if (!wall_ahead(o))
        return false;
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
    return true;
}

/* @routine 0B4B:7B6: its walk list; on each new frame a step of its walk's direction. */
static void walk(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (step_list(slot, S6B_LIST_WALK) != FRAME_CHANGED)
        return;
    /* LIVE: the fraction is the last leap's or struck's X speed's (their tables have fractions) when it walks again */
    o->vx = (int16_t)((o->vx & 0x00FF) | (uint16_t)stage6s_boss_walk_vx_high(own(slot)->walk_dir) << 8);
    (void)step_x(slot);
}

/* @routine 0B4B:807: its walk's wait; at its end the pick (state 7) with the next walk's length: true.
   @routine 0B4C:007 CountDownOrPickNextTimer */
static bool walk_done(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6sBoss *b = own(slot);

    if (b->wait != 0) {
        b->wait--;
        return false;
    }
    restart_list(o);
    o->state = 7;
    b->struck = 0;
    b->walks++;
    b->wait = stage6s_boss_walk_length(b->walks & 0x03u);
    return true;
}

/* @routine 0B4C:2BD: on every fourth frame, sound $19 and a thrown item (kind $9A, number 1, a random row) from slot $20. */
static void stomp_debris(unsigned slot)
{
    Object *p;
    int to;

    if ((own(slot)->frames & 0x03u) != 0)
        return;
    sound_play(0x19);
    to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
    if (to < 0)
        return;
    object_start_at_place(0x9A, slot, (unsigned)to);
    p = &g.objects[to];
    THROWN_NUMBER(p) = 1;
    THROWN_ROW(p) = next_random(&g.random) & 0x07u;
}

/* @routine 0B4C:336: at frame $24 of its slam, sound $19 and two map entries marked on the floor's row under it. */
static void slam_mark(unsigned slot)
{
    const Object *o = &g.objects[slot];
    unsigned map_x;
    MapPlace at;
    npce_map_entry mark = map_entry_from_word(0x518F);

    if (o->frame != 0x24)
        return;
    sound_play(0x19);
    map_x = (unsigned)(((object_x_screen(o) + g.x_hi_screen[0]) << 8) + object_px_x_in_screen(o) + scroll_px_in_screen(g.scroll_x[0]));
    at = stage6s_slam_place((uint8_t)(((map_x - 0x200u) >> 3) & 0x3Fu));
    map_put(at.column, at.row, mark);
    at = map_place_after(at, 1);
    map_put(at.column, at.row, mark);
}

/* @routine 0B4C:38C: at frame $27 of its slam, sound $B5 and five leapers (kind $27, numbered 0 to 4) from slot $20. */
static void slam_leapers(unsigned slot)
{
    if (g.objects[slot].frame != 0x27)
        return;
    sound_play(0xB5);
    for (uint8_t n = 0;; n++) {
        int to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);

        if (to < 0)
            return;
        object_start_at_place(0x27, slot, (unsigned)to);
        g.objects[to].facing_left = g.objects[slot].facing_left;
        OBJECT_OWN(Stage6sBossShared, &g.objects[to])->unread[0] = n;
        if (n == 4)
            return;
    }
}

/* @routine 0B4C:689 ThrowOnCounts0B4C: dying, at sixteen counts a kind $9E from slot $30 with that count's speeds, sound $18, moved once. */
static void throw_on_counts(unsigned slot)
{
    uint8_t now = own(slot)->wait;

    for (unsigned n = 0; n < STAGE6S_BOSS_THROWS; n++) {
        Object *piece;
        int to;

        if (now != stage6s_boss_throw_count(n))
            continue;
        to = object_find_free(0x30u, 0x40u);
        if (to < 0)
            return;
        object_start_at_place(0x9E, slot, (unsigned)to);
        sound_play(0x18);
        piece = &g.objects[to];
        piece->vx = stage6s_boss_throw_vx(n);        /* find_free emptied the slot: the fractions were 0 */
        piece->vy = stage6s_boss_throw_vy(n);
        object_apply_velocity((unsigned)to);
        return;
    }
}

/*
 * @routine 0B4C:2E1 ListThenState5When0B4C
 * @routine 0B4C:6F3 ScriptByFrame0B4C
 * @routine 0B4C:4A2 ListThenState5_0B4C
 * @routine 0B4C:4FC StartPairFacing0B4C
 * @routine 0B4C:243 MoveStopAtWall0B4C
 * @routine 0B4C:19B ListSpit0B4C
 * @routine 0B4C:1F6 ChargeThenBrake0B4C
 * @routine 0B4B:64C JumpByStateTable0B4B64C
 * @routine 0B4C:0D7 JumpByPhaseTable0B4C0D7
 * @routine 0B4C:051 StepListThenPickStateByLuck
 * @routine 0B4C:0EF StepListThenLeapByDistance
 * @routine 0B4C:18A CountDownThenState5
 * @routine 0B4C:447 SoundThenLeapByFacing
 * @routine 0B4C:273 SpitThenLeapByFacing0B4C
 * @routine 0B4C:522 ListSoundThenTurnLeap0B4C
 * @routine 0B4C:5E5 FallListThenRest0B4C
 * @routine 0B4C:584 ListThenJumpWhen0B4C
 * @routine 0B4C:034 CountDownThenHopAwayFromPlayer
 * @routine 0B4C:15F StepListFallThenSoundAtGround
 * @routine 0B4C:46F StepListFallThenCountLandings
 * @routine 0B4C:627 RideThrowing0B4C
 */
static void run_state(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6sBoss *b = own(slot);
    FrameStep step;
    uint8_t frame;

    switch (o->state) {
    case 0:                             /* @routine 0B4B:67E: its record; its hitbox follower (kind $26) in slot $11 */
        (void)object_load_record(slot);
        b->wait = 0x60;
        object_clear(0x11);
        object_start_at_place(0x26, slot, 0x11);
        break;
    case 1:                             /* @routine 0B4B:690: at screen 2, after its wait: tile script 0, the scatter, sound $56 */
        if (g.x_hi_screen[0] != 2 || --b->wait != 0)
            break;
        draw_tile_script(0, 0);
        stage6s_send_scatter(slot);
        sound_play(0x56);
        g.scroll_x_max = 0x0280;
        b->wait = 0x60;
        o->state++;
        break;
    case 2:                             /* @routine 0B4B:6BD: the stage's music again */
        if (--b->wait != 0)
            break;
        g.stage_flags &= (uint8_t)~0x18u;
        music_track_again();
        b->shows_hitbox = 1;
        b->wait = 1;
        o->state++;
        break;
    case 3:                             /* @routine 0B4B:6D7: wakes through its steps, then leaps up */
        if (--b->wait == 0) {
            b->wake_step++;
            b->wait = stage6s_boss_wake_wait(b->wake_step);
        }
        frame = stage6s_boss_wake_frame(b->wake_step);
        if (frame != 0xFF) {
            o->frame = frame;
            script_slot_start(5, 1, stage6s_boss_wake_script(b->wake_step));
            break;
        }
        g.stage_flags |= 0x04u;
        o->frame = 0x2D;
        o->vx = 0x0100;                 /* the stream emptied the slot and no speed was written before its wake: the fractions are 0 */
        o->vy = (int16_t)0xFA00;
        o->hitbox_on = HIT_ON;
        b->wait = 0x30;
        o->state++;
        break;
    case 4:                             /* @routine 0B4B:76E: lands, sound $4A */
        if (!fall_to_floor(slot))
            break;
        sound_play(0x4A);
        o->state++;
        break;
    case 5:                             /* @routine 0B4B:79B: walks towards the player; near him, state 6 */
        if (walk_done(slot))
            break;
        walk(slot);
        b->walk_dir = o->facing_left;
        if (object_distance_x(slot).distance < 0x28)
            o->state = 6;
        break;
    case 6:                             /* @routine 0B4B:834: walks away; far off, state 5 */
        if (walk_done(slot))
            break;
        walk(slot);
        b->walk_dir = (uint8_t)(o->facing_left ^ 1u);
        if (object_distance_x(slot).distance >= 0x40)
            o->state = 5;
        break;
    case 7:                             /* @routine 0B4B:851: picks its next move by its health */
        /* LDA $27A8,X / BNE: the test is of the state (7 here, never zero), not the substate, so the list is always stepped and
           the frame-4 step on (INC $2800,X) never runs */
        if (o->state == 0) {
            if (o->frame == 4) {
                o->substate++;
                break;
            }
        } else if (step_list(slot, S6B_LIST_PICK) != FRAME_LIST_ENDED) {
            break;
        }
        o->frame = 2;
        o->facing_left = object_side_of_player(slot) & 0x01u;
        o->anim_timer = 0;
        {
            uint8_t row = (uint8_t)((o->health >> 1) & 0xF0u);

            o->state = stage6s_boss_move_state(stage6s_boss_move_pick((uint8_t)(row + (next_random(&g.random) & 0x0Fu))));
        }
        o->substate = 0;
        break;
    case 8:                             /* @routine 0B4C:3B8: far off, a swipe (state 9); else a jab */
        if (o->substate == 0) {
            if (object_distance_x(slot).distance >= 0x58)
                o->state = 9;
            o->substate++;
            break;
        }
        step = step_list(slot, S6B_LIST_JAB);
        if (step == FRAME_LIST_ENDED) {
            restart_list(o);
            o->state = 5;
            break;
        }
        if (step != FRAME_CHANGED || o->frame != 0x12)
            break;
        sound_play(0x2C);
        /* LIVE: the fraction is the X speed's left by a leap or a struck throw-back (states 5 and 6 walk on with it) */
        o->vx = (int16_t)((o->vx & 0x00FF) | (uint16_t)stage6s_boss_jab_step(o->facing_left) << 8);
        (void)step_x(slot);
        break;
    case 9:                             /* @routine 0B4C:409 */
        if (step_list(slot, S6B_LIST_SWIPE) != FRAME_LIST_ENDED)
            break;
        restart_list(o);
        o->state = 5;
        break;
    case 0x0A:                          /* @routine 0B4B:8D7: crouches, leaps at the player (sound $B5), lands (sound $4A) */
        switch (o->substate) {
        case 0:
            if (step_list(slot, S6B_LIST_CROUCH) != FRAME_LIST_ENDED)
                break;
            sound_play(0xB5);
            restart_list(o);
            {
                Stage6sSpeed s = stage6s_boss_leap(object_distance_x(slot).distance >> 5);

                o->vx = s.vx;
                o->vy = s.vy;
            }
            o->substate++;
            if (o->facing_left != 0)
                object_negate_velocity_x(slot);
            break;
        case 1:
            (void)step_list(slot, S6B_LIST_LEAP);
            if (!fall_to_floor(slot))
                break;
            sound_play(0x4A);
            b->count = 0x28;
            o->substate++;
            break;
        case 2:
            if (--b->count != 0)
                break;
            restart_list(o);
            o->state = 5;
            break;
        default:
            break;
        }
        break;
    case 0x0B:                          /* @routine 0B4B:99B: breathes fire: at frame $15 sound $20 and the flame in slot $51 */
        step = step_list(slot, S6B_LIST_BREATHE);
        if (step == FRAME_LIST_ENDED) {
            object_clear(FLAME_SLOT);
            restart_list(o);
            o->state = 5;
            break;
        }
        if (step != FRAME_CHANGED || o->frame != 0x15)
            break;
        sound_play(0x20);
        object_start_at_place(0x25, slot, FLAME_SLOT);
        g.objects[FLAME_SLOT].facing_left = o->facing_left;
        break;
    case 0x0C:                          /* @routine 0B4B:9DC: charges (sound $B6) to a wall, stomps, hops and falls */
        switch (o->substate) {
        case 0:
            step = step_list(slot, S6B_LIST_CHARGE);
            if (step == FRAME_LIST_ENDED) {
                sound_play(0xB6);
                b->walk_dir = o->facing_left;
                o->vx = stage6s_boss_charge_run_vx(o->facing_left);
                o->vy = 0;
                o->frame = 0x19;
                o->substate++;
                break;
            }
            if (step != FRAME_CHANGED)
                break;
            /* LIVE: the fraction is the X speed's left by a leap or a struck throw-back */
            o->vx = (int16_t)((o->vx & 0x00FF) | (uint16_t)stage6s_boss_charge_step(o->facing_left) << 8);
            (void)step_x(slot);
            (void)step_x(slot);
            break;
        case 1:
            object_apply_velocity_x(slot);
            (void)object_probe_terrain(0x22, slot, 6, PROBE_LOOK_PLAIN);
            if (!wall_ahead(o))
                break;
            b->count = 0x60;
            restart_list(o);
            o->substate++;
            break;
        case 2:
            stomp_debris(slot);
            (void)step_list(slot, o->facing_left ? S6B_LIST_STOMP_LEFT : S6B_LIST_STOMP_RIGHT);
            if (--b->count != 0)
                break;
            /* substate 0 ended with vx = the run's whole speed and vy = 0, and substates 1 and 2 only move it and probe: the
               fractions are 0 (step_x's negate of a fraction-0 speed keeps it 0) */
            o->vx = stage6s_boss_stomp_hop_vx(o->facing_left);
            o->vy = (int16_t)0xF900;
            restart_list(o);
            o->substate++;
            break;
        case 3:
            (void)step_list(slot, S6B_LIST_STOMP_FALL);
            if (!fall_to_floor(slot))
                break;
            restart_list(o);
            o->state = 5;
            break;
        default:
            break;
        }
        break;
    case 0x0D:                          /* @routine 0B4C:304: the slam */
        step = step_list(slot, S6B_LIST_SLAM);
        if (step == FRAME_LIST_ENDED) {
            o->state = 5;
            break;
        }
        if (step != FRAME_CHANGED)
            break;
        slam_mark(slot);
        slam_leapers(slot);
        break;
    case STATE_STRUCK:                  /* @routine 0B4C:42F: thrown back (sound $B8); after three, it walks at once */
        switch (o->substate) {
        case 0:
            sound_play(0xB8);
            o->vx = stage6s_boss_struck_vx(o->facing_left);
            o->vy = (int16_t)0xFCC0;
            o->substate++;
            break;
        case 1:
            (void)step_list(slot, S6B_LIST_STRUCK);
            if (!fall_to_floor(slot))
                break;
            restart_list(o);
            o->state = 6;
            b->wait >>= 1;
            if (++b->struck >= 3)
                b->wait = 0;
            break;
        case 2:
            o->damage_row = 4;
            if (step_list(slot, S6B_LIST_STRUCK_END) != FRAME_LIST_ENDED)
                break;
            restart_list(o);
            o->state = 5;
            break;
        default:
            break;
        }
        break;
    case STATE_DEAD:                    /* @routine 0B4C:4DB */
        g.keeps_last_point = 1;
        switch (o->substate) {
        case 0:                         /* kind $2D in slot $51 and kind $2E in slot $11 */
            o->facing_left = object_side_of_player(slot) & 0x01u;
            object_clear(FLAME_SLOT);
            object_start_at_place(0x2D, slot, FLAME_SLOT);
            g.objects[FLAME_SLOT].facing_left = o->facing_left;
            object_clear(0x11);
            object_start_at_place(0x2E, slot, 0x11);
            o->substate++;
            break;
        case 1:                         /* it writhes (sound $19 at frame $3E), then staggers */
            (void)fall_to_floor(slot);
            step = step_list(slot, S6B_LIST_DYING);
            if (step == FRAME_LIST_ENDED) {
                o->facing_left = object_side_of_player(slot) & 0x01u;
                o->vx = stage6s_boss_stagger_vx(o->facing_left);
                o->substate++;
                break;
            }
            if (step == FRAME_CHANGED && o->frame == 0x3E)
                sound_play(0x19);
            break;
        case 2:                         /* staggers to a wall, spurting debris, then topples */
            (void)step_list(slot, S6B_LIST_STAGGER);
            stage6s_debris_spurt(slot, b->frames);
            if (!step_x(slot))
                break;
            /* X: the stagger set a whole speed and substate 2 only steps and negates it: the fraction is 0.
               Y: LIVE, the fraction is what the dying fall's gravity (substate 1) had added since its Y speed was zeroed */
            o->vx = stage6s_boss_topple_vx(o->facing_left);
            o->vy = (int16_t)((o->vy & 0x00FF) | 0xFA00);
            restart_list(o);
            o->substate++;
            break;
        case 3:                         /* every fourth frame it topples, falling */
            if ((b->frames & 0x03u) != 0)
                break;
            (void)step_list(slot, S6B_LIST_TOPPLE);
            object_apply_gravity_unlimited(slot);
            object_apply_velocity_y(slot);
            if (o->vy < 0)
                break;
            b->wait = 0x40;
            restart_list(o);
            o->vx = 0;
            o->hitbox_on = 0;
            o->substate++;
            break;
        case 4:                         /* every fourth frame it collapses, throwing pieces and bouncing; then its remains */
            if ((b->frames & 0x03u) != 0)
                break;
            if (step_list(slot, S6B_LIST_COLLAPSE) == FRAME_LIST_ENDED) {
                b->shows_hitbox = 0;
                object_clear(0x11);
                o->kind = 0x30;
                o->state = 0;
                break;
            }
            b->wait--;
            throw_on_counts(slot);
            if ((uint8_t)(o->frame - 0x48u) < 3)
                script_slot_start(5, 1, stage6s_boss_collapse_script((uint8_t)(o->frame - 0x48u)));
            if (!fall_to_floor(slot))
                break;
            o->vy = stage6s_boss_bounce_vy(b->struck);
            if (b->struck != 2)
                b->struck++;
            break;
        default:
            break;
        }
        break;
    default:
        break;
    }
}

/*
 * @routine 0B4B:556 BossFrameRoutinesB
 * WHAT IT DOES: Kind $24. Counts its frames; every 8 frames in some states it turns to the player; its damage row by its state, and in
 * some states a hit of 5 or more staggers it (state $0E); dead (not yet in state $0F) sound $B7, stopped, state $0F; while hittable
 * its hitbox by its frame; its state; then, while it shows, its frame starts list channel 5's list $82 plus the frame.
 */
void stage6s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6sBoss *b = own(slot);

    b->frames++;
    if ((b->frames & 0x07u) == 0 && stage6s_boss_faces(o->state))              /* @routine 0B4B:57E */
        o->facing_left = object_side_of_player(slot) & 0x01u;
    o->damage_row = stage6s_boss_damage_row(o->state);                          /* @routine 0B4B:5AE */
    if (stage6s_boss_staggers(o->state) && o->hit_taken >= 5) {
        o->state = STATE_STRUCK;
        o->substate = 0;
        restart_list(o);
    }
    if ((o->hit_status & 0x80u) != 0 && o->state != STATE_DEAD) {             /* @routine 0B4B:5F2 */
        sound_play(0xB7);
        restart_list(o);
        o->vx = 0;
        o->vy = 0;
        o->state = STATE_DEAD;
        o->substate = 0;
    }
    if (o->hitbox_on != 0) {                                                    /* @routine 0B4B:620 */
        Stage6sHitbox box = stage6s_boss_hitbox((uint8_t)(o->frame - 1u));

        o->hitbox_on = HIT_ON;
        o->hitbox_dx = box.dx;
        o->hitbox_dy = box.dy;
        o->hitbox_half_w = box.half_w;
        o->hitbox_half_h = box.half_h;
    }
    run_state(slot);
    if (b->shows_hitbox != 0)
        list_channel_start(5, 2, (uint8_t)(o->frame - 1u + 0x83u));
}
