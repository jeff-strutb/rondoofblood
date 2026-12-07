/*
 * stage12s_twins.c: stage 12's secret route's twins, kinds $3F (slot $11) and $40 (slot $12) (the record's CheckedJump13FC1C2 and
 * CheckedJump13FD11C), written from the reference C (the two share all but their entry and one lunge). They rise in, wander about the boss (slot $10), and when it roars attack by its pick: a
 * lunge at the player, a dive from above, or homing on the core (kind $42 in slot $13) and orbiting it. When the boss dies they home
 * on the core, orbit it while it lives, then fall burning (sound $13, kind $9C) and go.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage12s_tables.h"
#include "math/math.h"
#include "object/stage12s.h"
#include "player/player.h"

#define BOSS_SLOT 0x10u
#define CORE_SLOT 0x13u
#define KIND_DEBRIS 0x9C
#define DEAD_FLAG 0x80u
#define HIT_ON 2
#define DAMAGING_HIT 5
#define RASTER_EFFECT 0x0B
#define RASTER_ARG 0xBF

enum { STATE_START, STATE_RISE, STATE_WANDER, STATE_ATTACK, STATE_DYING };

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0: its heading */
    uint16_t speed;                     /* places 1 (high) and 2 (low): 8.8 */
    uint8_t point;                      /* place 3: the point about the boss it wanders to */
    uint8_t count;                      /* place 5: its waits */
    uint16_t lunge_count;               /* its lunge's count ($0100 down) */
    uint8_t wander;                     /* place 6: frames before it picks another point */
    uint8_t phase;                      /* place 7: counts every frame */
    uint8_t pick;                       /* place 8: the attack the boss's roar picked */
} Stage12sTwin;
OBJECT_OWN_FITS(Stage12sTwin);

/* What differs between the two. */
typedef struct TwinSide {
    bool armed;                         /* twin B: start argument 1 */
    int16_t entry_step_x;               /* its entry's step's X speed (8.8, whole pixels) */
    Stage12sTwinList rise_list;
    uint8_t rise_top;                   /* the Y it rises to */
    uint8_t wander_top, wander_accel, wander_slow;
    uint8_t lunge_accel, lunge_slow;
    int16_t lunge_dx, lunge_dy;         /* its lunge's aim, offset from the player */
} TwinSide;

static const TwinSide TWIN_A = { false, -0x0C00, S12T_LIST_RISE_A, 0x20, 6, 0x20, 0x20, 0x0C, 0x04, 0x0010, -0x0020 };
static const TwinSide TWIN_B = { true, 0x0C00, S12T_LIST_RISE_B, 0x40, 4, 0x40, 0x20, 0x0A, 0x02, -0x0010, 0x0020 };

static Stage12sTwin *own(unsigned slot)
{
    return OBJECT_OWN(Stage12sTwin, &g.objects[slot]);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static FrameStep step(unsigned slot, Stage12sTwinList list)
{
    return object_play_list(slot, stage12s_twin_list(list));
}

static uint16_t px16(const Object *o)
{
    return object_px_x(o);
}

static uint16_t py16(const Object *o)
{
    return object_px_y(o);
}

static void fly(unsigned slot)
{
    object_set_velocity_from_angle(&g.objects[slot], own(slot)->angle, own(slot)->speed);
    object_apply_velocity(slot);
}

/* @routine 13FC:374: aimed within 4 of `target`, it speeds up by `accel` to `top` (whole pixels); else it slows by `slow` while it
   has whole pixels of speed. */
static void adjust_speed(unsigned slot, uint8_t target, uint8_t top, uint8_t accel, uint8_t slow)
{
    Stage12sTwin *t = own(slot);

    if ((uint8_t)(t->angle - target + 4u) < 8) {
        if ((uint8_t)step_whole((int16_t)t->speed) >= top) {
            t->speed = (uint16_t)step_with_whole(0, (int8_t)top);     /* a whole-valued speed: the top pixels, no fraction */
            return;
        }
        t->speed = (uint16_t)(t->speed + accel);
        return;
    }
    if (step_whole((int16_t)t->speed) == 0)
        return;
    t->speed = (uint16_t)(t->speed - slow);
}

/* Turned toward `target` by `step`, its low bits by `mask` kept, then its speed adjusted. */
static void steer(unsigned slot, uint8_t target, uint8_t step_size, uint8_t mask, uint8_t top, uint8_t accel, uint8_t slow)
{
    Stage12sTwin *t = own(slot);

    t->angle = (uint8_t)(turn_angle_toward(t->angle, target, step_size) & mask);
    adjust_speed(slot, target, top, accel, slow);
}

/* @routine 13FC:323: it flies at its point about the boss, turning 4 at a time. */
static void fly_to_point(unsigned slot, uint8_t top, uint8_t accel, uint8_t slow)
{
    const Object *o = &g.objects[slot];
    const Object *boss = &g.objects[BOSS_SLOT];
    unsigned n = own(slot)->point;
    uint8_t target;

    fly(slot);
    target = angle_between(px16(o), py16(o), (uint16_t)(px16(boss) + stage12s_twin_point_dx(n)),
                           (uint16_t)(py16(boss) + stage12s_twin_point_dy(n)));
    steer(slot, target, 4, 0xFC, top, accel, slow);
}

/* @routine 13FC:308: every $50 to $8F frames another of the first eight points; then it flies there. */
static void wander(unsigned slot, const TwinSide *side)
{
    Stage12sTwin *t = own(slot);

    if (t->wander == 0) {
        t->wander = (uint8_t)((next_random(&g.random) & 0x3Fu) + 0x50u);
        t->point = (uint8_t)(next_random(&g.random) & 0x07u);
    }
    t->wander--;
    fly_to_point(slot, side->wander_top, side->wander_accel, side->wander_slow);
}

/* @routine 13FC:66C (and 13FC:7A5): its float list homing on the core (turning 8, to 2 pixels, by 8); after its wait, or within 3
   of the core either way, hittable and on: true. */
static bool home_to_core(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sTwin *t = own(slot);
    const Object *core = &g.objects[CORE_SLOT];
    uint16_t dx, dy;

    (void)step(slot, S12T_LIST_FLOAT);
    fly(slot);
    steer(slot, angle_between(px16(o), py16(o), px16(core), py16(core)), 8, 0xF8, 2, 8, 8);
    if (--t->count != 0) {
        dx = (uint16_t)(px16(o) - px16(core) + 3u);     /* within 3 of the core: the shifted difference is under 7 */
        if (dx >= 7)
            return false;
        dy = (uint16_t)(py16(o) - py16(core) + 3u);
        if (dy >= 7)
            return false;
    }
    o->hitbox_on = HIT_ON;
    restart_list(o);
    return true;
}

/* At the core's phase (turned by its start argument) and its size. */
static void orbit_velocity(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Stage12sCore *c = OBJECT_OWN(Stage12sCore, &g.objects[CORE_SLOT]);

    object_copy_place(CORE_SLOT, slot);
    object_set_velocity_from_angle(o, (uint8_t)(c->phase + stage12s_twin_orbit_offset(o->start_arg)), c->size);
}

/* ---- the attack (state 3) ---- */

static void attack(unsigned slot, const TwinSide *side)
{
    Object *o = &g.objects[slot];
    Stage12sTwin *t = own(slot);
    const Object *p = &g.objects[PLAYER_SLOT];
    FrameStep s;

    switch (o->substate) {
    case 0:                             /* @routine 13FC:405: its attack by the pick (sound $26 for the lunge) */
        restart_list(o);
        o->substate = stage12s_twin_attack_step(t->pick);
        if (o->substate == 1)
            sound_play(0x26);
        break;
    case 1:                             /* @routine 13FC:422: it opens, hittable, its touch $12, still, a count of $0100 */
        if (step(slot, S12T_LIST_OPEN) != FRAME_LIST_ENDED)
            break;
        o->hitbox_on = HIT_ON;
        o->touch_hit = 0x12;
        t->speed = 0;
        t->lunge_count = 0x0100;
        o->substate++;
        break;
    case 2:                             /* @routine 13FC:468 (twin B: 13FD:208): it lunges at the player turning 2 at a time; a
                                           damaging hit sends it away at 2.5; at its count's end it closes */
        (void)step(slot, S12T_LIST_LUNGE);
        if (o->hit_taken >= DAMAGING_HIT) {     /* @routine 13FC:4FA */
            t->angle = (uint8_t)(angle_between(px16(o), py16(o), px16(p), py16(p)) + 0x80u);
            t->speed = 0x0280;
        }
        fly(slot);
        steer(slot, angle_between_offset(object_px_x(o), object_px_y(o), object_px_x(p), object_px_y(p), side->lunge_dx,
                                         side->lunge_dy),
              2, 0xFE, 2, side->lunge_accel, side->lunge_slow);
        t->lunge_count--;
        if (t->lunge_count != 0)
            break;
        o->hitbox_on = 0;
        o->touch_hit = 2;
        restart_list(o);
        o->substate++;
        break;
    case 3:                             /* @routine 13FC:515: it closes, then wanders */
        if (step(slot, S12T_LIST_CLOSE) != FRAME_LIST_ENDED)
            break;
        o->state = STATE_WANDER;
        o->substate = 0;
        break;
    case 4:                             /* @routine 13FC:53A: the dive: a wait of $40 */
        t->count = 0x40;
        o->substate++;
        break;
    case 5:                             /* @routine 13FC:543: it flies to the point above the boss; then the band, hittable, 3 dives */
        (void)step(slot, S12T_LIST_FLOAT);
        t->point = 8;
        fly_to_point(slot, 2, 4, 4);
        if (--t->count != 0)
            break;
        g.raster_effect = RASTER_EFFECT;
        g.raster_arg = RASTER_ARG;
        o->hitbox_on = HIT_ON;
        restart_list(o);
        t->count = 3;
        o->substate++;
        break;
    case 6:                             /* @routine 13FC:586: it dives on its list (sound $49 at frame $43) at the point 60 to the
                                           side of the player at Y $48, turning 8; after three lists the band off, back to wandering */
        s = step(slot, S12T_LIST_DIVE);
        if (s == FRAME_LIST_ENDED && --t->count == 0) {
            g.raster_effect = 0;
            g.raster_arg = 0;
            o->hitbox_on = 0;
            restart_list(o);
            o->state = STATE_WANDER;
            o->substate = 0;
            break;
        }
        if (o->frame == 0x43)
            sound_play(0x49);
        fly(slot);
        steer(slot, angle_between(px16(o), py16(o), (uint16_t)(px16(p) + stage12s_twin_dive_dx((t->phase >> 7) & 1u)), 0x0048),
              8, 0xF8, 3, 0x0C, 0x0E);
        break;
    case 7:                             /* @routine 13FC:663: the orbit: a wait of $F0 */
        t->count = 0xF0;
        o->substate++;
        break;
    case 8:                             /* @routine 13FC:66C */
        if (home_to_core(slot))
            o->substate++;
        break;
    case 9:                             /* @routine 13FC:722: it orbits the core at half its X speed while the core lives */
        (void)step(slot, S12T_LIST_ORBIT);
        if (g.objects[CORE_SLOT].kind == 0) {
            o->hitbox_on = 0;
            restart_list(o);
            o->state = STATE_WANDER;
            o->substate = 0;
            break;
        }
        orbit_velocity(slot);
        o->vx = (int16_t)(o->vx >> 1);
        object_apply_velocity(slot);
        break;
    default:
        /* the substate table at $BBF1 (twin B: $C1F4) holds 10 words, substates 0 to 9; the next words are $089E, $9E34 (twin B: $E9A9, $1085), not code */
        fprintf(stderr, "rondo: stage12s_twins.c attack: substate %u is past the 10 substates of the table\n", (unsigned)o->substate);
        exit(1);
    }
}

/* ---- dying (state 4) ---- */

static void dying(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sTwin *t = own(slot);
    int to;

    switch (o->substate) {
    case 0:                             /* @routine 13FC:793: not hit-tested, a wait of $C0 */
        o->hitbox_on = 0;
        restart_list(o);
        t->count = 0xC0;
        o->substate++;
        break;
    case 1:                             /* @routine 13FC:7A5 */
        if (home_to_core(slot))
            o->substate++;
        break;
    case 2:                             /* @routine 13FD:05B: it orbits the core on its list by its start argument (X only); with the
                                           core gone it drops to Y $BC blinking, a wait of $60 */
        (void)object_play_list(slot, stage12s_twin_dying_list(o->start_arg));
        if (g.objects[CORE_SLOT].kind != 0) {
            orbit_velocity(slot);
            object_apply_velocity_x(slot);
            break;
        }
        o->hitbox_on = 0;
        object_set_px_y_in_screen(o, 0xBC);
        restart_list(o);
        o->sprite_attr |= 0x10u;
        t->count = 0x60;
        o->substate++;
        break;
    case 3:                             /* @routine 13FD:0E9: it burns (now and then sound $13 and debris 16 up from the floor in a
                                           free slot from $20); then it goes */
        (void)step(slot, S12T_LIST_FLOAT);
        if ((next_random(&g.random) & 0x07u) == 0) {     /* @routine 13FD:100 */
            to = object_find_free(0x20, 0x40);
            if (to >= 0) {
                sound_play(0x13);
                object_start_at_place(KIND_DEBRIS, slot, (unsigned)to);
                object_set_px_y_in_screen(&g.objects[to], 0xB0);
            }
        }
        if (--t->count == 0)
            object_clear(slot);
        break;
    default:
        /* the substate table at $BF8B holds 4 words, substates 0 to 3 ($BF93, $BFA5, $C05B, $C0E9); the next word is $509E, not code */
        fprintf(stderr, "rondo: stage12s_twins.c dying: substate %u is past the 4 substates of the table\n", (unsigned)o->substate);
        exit(1);
    }
}

/* ---- every frame ---- */

/* @routine 13FC:1EA: off the screen's sides or ends by two screens, held at one. */
static void hold_screens(Object *o)
{
    const int16_t x = object_px_x_signed(o);          /* the signed whole pixel position */
    const int16_t y = object_px_y_signed(o);

    if (x >= -0x0200 && x < -0x0100) {      /* screen -2 to -1: 256 pixels more, the pixel low byte and fraction as they were */
        o->x = (o->x + 0x010000u) & OBJ_POS_MASK;
        return;
    }
    if (x >= 0x0200 && x < 0x0300) {        /* screen 2 to 1: 256 pixels less */
        o->x = (o->x - 0x010000u) & OBJ_POS_MASK;
        return;
    }
    if (y >= -0x0200 && y < -0x0100)
        o->y = (o->y + 0x010000u) & OBJ_POS_MASK;
    else if (y >= 0x0200 && y < 0x0300)
        o->y = (o->y - 0x010000u) & OBJ_POS_MASK;
}

/* @routine 13FC:218: with the boss dead before its dying, it dies too. */
static void follow_boss_death(Object *o)
{
    if (o->state >= STATE_DYING || (g.objects[BOSS_SLOT].hit_status & DEAD_FLAG) == 0)
        return;
    o->state = STATE_DYING;
    o->substate = 0;
}

/* @routine 13FC:22F: its hitbox: tall ($0C by $40, $50 down) at frames $44 to $47, else 8 by 8. */
#define TALL_FRAME_FIRST 0x44u          /* its dive pose: frames $44 to $47 */
#define TALL_FRAME_END 0x48u

static void twin_hitbox(Object *o)
{
    if (o->frame >= TALL_FRAME_FIRST && o->frame < TALL_FRAME_END) {
        o->hitbox_dy = 0x50;
        o->hitbox_half_w = 0x0C;
        o->hitbox_half_h = 0x40;
        return;
    }
    o->hitbox_dy = 0;
    o->hitbox_half_w = 8;
    o->hitbox_half_h = 8;
}

static void twin_frame(unsigned slot, const TwinSide *side)
{
    Object *o = &g.objects[slot];
    Stage12sTwin *t = own(slot);
    uint8_t roar;

    t->phase++;
    hold_screens(o);
    follow_boss_death(o);
    twin_hitbox(o);
    switch (o->state) {
    case STATE_START:                   /* @routine 13FC:256 (twin B: 13FD:144) */
        (void)object_load_record(slot);
        if (side->armed) {
            o->start_arg = 1;
        } else {
            /* half a turn from the next slot's (its twin's) phase */
            t->phase = (uint8_t)(OBJECT_OWN(Stage12sTwin, &g.objects[slot + 1u])->phase + 0x80u);
        }
        o->vx = side->entry_step_x;
        object_apply_velocity_x(slot);
        o->vy = -0x0180;
        break;
    case STATE_RISE:                   /* @routine 13FC:275 (twin B: 13FD:15F): it rises to its top */
        (void)step(slot, side->rise_list);
        object_apply_velocity_y(slot);
        /* the original tests the Y's low byte alone (calls_b6.c:ListRiseUntil13FC_275: y_lo >= $20) */
        if (object_px_y_in_screen(o) >= side->rise_top)
            break;
        restart_list(o);
        o->state++;
        break;
    case STATE_WANDER:                  /* @routine 13FC:2C9 (twin B: 13FD:1B3): it wanders until the boss roars */
        (void)step(slot, S12T_LIST_FLOAT);
        wander(slot, side);
        roar = OBJECT_OWN(Stage12sBoss, &g.objects[BOSS_SLOT])->roar;
        if (roar == 0)
            break;
        t->pick = roar;
        o->state = STATE_ATTACK;
        o->substate = 0;
        break;
    case STATE_ATTACK: attack(slot, side); break;
    case STATE_DYING: dying(slot); break;
    default:
        /* the state table at $B9E0 (twin B: $C13A) holds 5 words, states 0 to 4; the code follows at $B9EA ($C144), whose bytes are the words $70BD, $C92B (twin B: $D220, $A940) */
        fprintf(stderr, "rondo: stage12s_twins.c twin_frame: state %u is past the 5 states of the table\n", (unsigned)o->state);
        exit(1);
    }
}

/*
 * @routine 13FC:1C2 CheckedJump13FC1C2
 * WHAT IT DOES: Twin A's frame (the table at $B9E0).
 * WAITS: no.
 */
void stage12s_kind_3f(unsigned slot)
{
    twin_frame(slot, &TWIN_A);
}

/*
 * @routine 13FD:11C CheckedJump13FD11C
 * WHAT IT DOES: Twin B's frame (the table at $C13A).
 * WAITS: no.
 */
void stage12s_kind_40(unsigned slot)
{
    twin_frame(slot, &TWIN_B);
}
