/*
 * stage9_riser.c: stage 9's riser (kind $3F): it rises out of the water swaying, weaves, dives at the player, lands, walks, spits a
 * walker (kind $41), bounces and slides, hops, and falls away when killed. Written from the reference C (src/rondo: checked_jump_b.c,
 * calls_b11.c, calls_b6.c, leaf_b3.c, calls_b13.c, calls_b27.c, calls_b29.c, calls_b.c, calls_b49.c, calls_b45.c, calls_b34.c,
 * calls_b4.c), and from the overlay's bytes where the reference C has no routine (its checks at $D5BE and $D5E1, and $D78E).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage9_tables.h"
#include "math/math.h"
#include "object/stage9.h"
#include "player/player.h"

typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t walk;                       /* place 1 (work_e): frames of its walk */
    uint16_t long_wait;                 /* places 2 and 3 (work_f high, work_g low) from its dive: frames before it hops (state 5) */
    uint8_t glow;                       /* place 4 (work_h): frames its attribute fades after its dive */
    uint8_t weave_y;                    /* place 5 (work_i): its weave's angle along Y */
    uint8_t sway;                       /* place 6 (work_j): its sway's angle along X */
    uint8_t bounces;                    /* place 7 (work_k): its bounces after a leap */
    uint8_t weave;                      /* frames of its weave: the original kept it in place 3 (work_g) before its dive, the place the long wait takes
                                           over at the dive; the two never live at once, so each is its own native field */
} Stage9Riser;
OBJECT_OWN_FITS(Stage9Riser);

#define HIT_DEAD 0x80u
#define RISER_ATTR 0x8F
#define RISER_RISE_VY ((int16_t)0xFF40)
#define SWAY_WIDTH 0x00A0u
#define WEAVE_DEPTH 0x0080u
#define SURFACE_Y 0xE0u                 /* it sways up until above Y low $E0 */
#define DIVE_NEAR 0x38u
#define DIVE_VY ((int16_t)0xF680)
#define DIVE_GLOW 0x40
#define DIVE_SOUND 0xCB
#define GLOW_ATTR 0x8C
#define DEBRIS_ROW 0xD0u
#define LAND_HEIGHT 0x0A
#define LAND_FRAME 0x66
#define WALK_FIRST 0x20
#define WALK_ON 0x40
#define EDGE_NEAR 0x40u                 /* past the first screen within 64 of it, it stays */
#define REQUEST_WALK 0x2B               /* floor and wall probes with their pushes */
#define LEAP_VY ((int16_t)0xFE00)
#define LEAP_HALF_W 0x16
#define LEAP_HALF_H 0x08
#define LEAP_FRAME 0x61
#define SPAWN_KIND 0x41
#define BOUNCE_HEIGHT 0x0C
#define BOUNCES 0x02u
#define SLIDE_END_VY ((int16_t)0xFD00)
#define SLIDE_END_HALF_W 0x0C
#define SLIDE_END_HALF_H 0x10
#define HOP_VY ((int16_t)0xFC00)
#define FALL_SPRITES 0x03
#define FALL_VY ((int16_t)0xFEFE)

enum RiserState {
    RISER_LOAD, RISER_SWAY, RISER_WEAVE, RISER_LAND, RISER_APPEAR, RISER_WALK, RISER_SPAWN, RISER_BOUNCE, RISER_HOP, RISER_FALL
};

static Stage9Riser *riser_of(unsigned slot)
{
    return OBJECT_OWN(Stage9Riser, &g.objects[slot]);
}

static void zero_speeds(Object *o)
{
    o->vx = 0;
    o->vy = 0;
}

/* The overlay's $D78E: not rising, frame $66; rising, its rising list. */
static void frame_by_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->vy >= 0) {
        o->frame = LAND_FRAME;
        return;
    }
    (void)object_play_list(slot, stage9_riser_rise_list());
}

/*
 * @routine 0EBF:648 PlaceAtRandom0EBF
 * @routine 0EBF:676 DriftWithScroll0EBF
 * WHAT IT DOES: On the first screen at one of eight X lows, drifted with the scroll while it moves, at one of four Y lows.
 */
static void place_at_random(Object *o)
{
    uint8_t speed;

    /* Kind $42's pieces start it at a place (the fractions come with it), so the fractions are kept: the screen and low bytes
       become the random low byte alone, as one whole-value operation. */
    o->x = (o->x & 0xFFu) | ((uint32_t)(uint8_t)stage9_riser_x(next_random(&g.random)) << 8);
    speed = g.speed_x[0];
    if (speed != 0)
        object_set_px_x(o, (uint16_t)(object_px_x(o) + (uint16_t)stage9_riser_drift(speed >> 7)));
    o->y = (o->y & 0xFFu) | ((uint32_t)(uint8_t)stage9_riser_y(next_random(&g.random)) << 8);
}

/*
 * @routine 0EC0:023 StopAtWall0EC0
 * WHAT IT DOES: With no floor ahead (its walk's probe, height $0A) it stops and lands again (state 3).
 */
static void stop_at_wall(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((object_probe_terrain(REQUEST_WALK, slot, LAND_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_FLOOR) != 0)
        return;
    zero_speeds(o);
    o->state = RISER_LAND;
}

/*
 * @routine 0EC0:06D ChooseAfterWalk0EC0
 * @routine 0EC0:0C0 SpeedByFacing0EC0
 * WHAT IT DOES: It faces the player and stops; at random it spits a walker (state 6), walks again (state 4), or leaps (Y speed -2, a
 * wide box, frame $61, no bounces yet, state 7) with its sliding speed.
 */
static void choose_after_walk(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t choice;

    o->facing_left = (uint8_t)(object_side_of_player(slot) & 0x01u);
    o->vx = 0;
    choice = stage9_riser_choice(next_random(&g.random) >> 4);
    if (choice == 0) {
        o->state = RISER_SPAWN;
        return;
    }
    if (choice == 1) {
        o->state = RISER_APPEAR;
        o->substate = 0;
        return;
    }
    o->vy = LEAP_VY;
    o->hitbox_half_w = LEAP_HALF_W;
    o->hitbox_half_h = LEAP_HALF_H;
    o->frame = LEAP_FRAME;
    riser_of(slot)->bounces = 0;
    o->state = RISER_BOUNCE;
    o->substate = 0;
    o->vx = stage9_riser_slide_vx(o->facing_left);
}

/*
 * @routine 0EC0:14E SlideToStop0EC0
 * WHAT IT DOES: It slows by its facing's drag; still moving it moves and lands (height $0C): off a ledge it stops and lands again
 * (state 3). Stopped or at a wall it hops up (Y speed -3, a narrower box) to land again.
 */
static void slide_to_stop(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned hits;

    o->vx = (int16_t)((uint16_t)o->vx + (uint16_t)stage9_riser_drag(o->facing_left));
    if (o->vx != 0) {
        hits = object_move_and_land(slot, BOUNCE_HEIGHT);
        if ((hits & PROBE_WALL) == 0) {
            if ((hits & PROBE_FLOOR) != 0)
                return;
            zero_speeds(o);
            o->state = RISER_LAND;
            o->substate = 0;
            return;
        }
    }
    o->anim_step = 0;
    o->anim_timer = 0;
    o->vx = 0;
    o->vy = SLIDE_END_VY;
    o->hitbox_half_w = SLIDE_END_HALF_W;
    o->hitbox_half_h = SLIDE_END_HALF_H;
    o->state = RISER_LAND;
}

/*
 * @routine 0EBF:592 CheckedJump0EBF592 (the table at $D5AA: states 0 to 9)
 * the overlay's checks at $D5BE and $D5E1
 * @routine 0EBF:610 LoadRiser0EBF
 * @routine 0EBF:699 SwayDownThenState0EBF
 * @routine 0EBF:6CA WeaveThenDive0EBF
 * @routine 0EBF:760 LandAnimateByRise0EBF
 * @routine 0EBF:7BE AppearThenWalk0EBF
 * @routine 0EC0:042 WalkUntilCount0EC0
 * @routine 0EC0:0E6 ListSpawnThenState4_0EC0
 * @routine 0EC0:11B BounceThenSlide0EC0
 * @routine 0EC0:1B4 HopFall0EC0
 * WHAT IT DOES: Kind $3F. In state 5 its long wait counts down, and at 0 it hops (state 8); hit to death before state 9 it falls away
 * (not hit-tested, sprite set 3, frame 0, Y speed -1.0078, state 9). 0: its record, attribute $8F, a random place, sway and weave,
 * facing the player, rising at 0.75. 1: it sways (twice along X) and rises until above Y low $E0. 2: it weaves; once its weave is
 * done, from $38 away it dives (Y speed -9.5, glowing $40 frames, sound $CB) with a random long wait. 3: its glow fades; through the
 * $Dx rows debris; it lands (height $0A), then appears. 4: still for $20 frames (gone if far past the screen), then walks. 5: it walks
 * $40 frames, then chooses. 6: its spawning list, then a walker (kind $41, its facing), and appears again. 7: it bounces twice, then
 * slides. 8: it hops (Y speed -4), debris through the $Dx rows. 9: its falling list, then gone.
 * WAITS: no.
 */
void stage9_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Riser *r = riser_of(slot);
    uint16_t pick;
    int to;

    if (o->state == RISER_WALK && --r->long_wait == 0)
        o->state = RISER_HOP;
    if ((o->hit_status & HIT_DEAD) != 0 && o->state < RISER_FALL) {
        o->hitbox_on = 0;
        o->anim_step = 0;
        o->anim_timer = 0;
        o->sprite_set = FALL_SPRITES;
        o->frame = 0;
        o->vy = FALL_VY;
        o->state = RISER_FALL;
    }
    switch (o->state) {
    case RISER_LOAD:
        (void)object_load_record(slot);
        o->sprite_attr = RISER_ATTR;
        place_at_random(o);
        r->sway = next_random(&g.random);
        r->weave = stage9_riser_weave(next_random(&g.random));
        o->facing_left = (uint8_t)(object_side_of_player(slot) & 0x01u);
        o->vy = RISER_RISE_VY;
        break;
    case RISER_SWAY:
        o->vx = (int16_t)(uint16_t)(scale_by_cosine(r->sway, SWAY_WIDTH) >> 8);
        object_apply_velocity_x(slot);
        r->sway++;
        object_apply_velocity(slot);
        if (object_y_screen(o) != 0)
            break;
        if (object_px_y_in_screen(o) >= SURFACE_Y)
            break;
        o->state++;
        break;
    case RISER_WEAVE:
        (void)object_play_list(slot, stage9_riser_weave_list());
        o->vy = (int16_t)(uint16_t)(scale_by_sine(r->weave_y, WEAVE_DEPTH) >> 8);
        object_apply_velocity_y(slot);
        o->vx = (int16_t)(uint16_t)(scale_by_cosine(r->sway, SWAY_WIDTH) >> 8);
        object_apply_velocity_x(slot);
        r->weave_y++;
        r->sway++;
        if (--r->weave == 0)
            break;
        if (object_distance_x(slot).distance < DIVE_NEAR)
            break;
        o->vy = DIVE_VY;
        r->glow = DIVE_GLOW;
        pick = next_random(&g.random);
        r->long_wait = stage9_riser_long_wait(pick);
        sound_play(DIVE_SOUND);
        o->state++;
        break;
    case RISER_LAND:
        if (r->glow != 0) {
            o->sprite_attr = (uint8_t)((r->glow >> 4) + GLOW_ATTR);
            r->glow--;
        }
        if ((object_px_y_in_screen(o) & 0xF0u) == DEBRIS_ROW)
            stage9_sound_then_debris(slot);
        if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) != 0) {
            o->substate = 0;
            o->state++;
        }
        frame_by_rise(slot);
        break;
    case RISER_APPEAR:
        if (o->substate == 0) {
            uint8_t across = object_x_screen(o);

            o->anim_step = 0;
            o->anim_timer = 0;
            o->vx = 0;
            r->walk = WALK_FIRST;
            o->substate++;
            if (across == 0)
                break;
            if ((across & 0x80u) == 0) {
                if (object_px_x_in_screen(o) < EDGE_NEAR)
                    break;
            } else if (object_px_x_in_screen(o) >= (uint8_t)(0x100u - EDGE_NEAR)) {
                break;
            }
            object_clear(slot);
            break;
        }
        (void)object_play_list(slot, stage9_riser_walk_list());
        if (--r->walk == 0) {
            o->facing_left = (uint8_t)(object_side_of_player(slot) & 0x01u);
            r->walk = WALK_ON;
            o->state++;
            o->substate = 0;
        }
        stop_at_wall(slot);
        break;
    case RISER_WALK:
        (void)object_play_list(slot, stage9_riser_walk_list());
        if (--r->walk == 0) {
            choose_after_walk(slot);
            break;
        }
        o->vx = stage9_riser_walk_vx(o->facing_left);
        object_apply_velocity_x(slot);
        stop_at_wall(slot);
        break;
    case RISER_SPAWN:
        if (object_play_list(slot, stage9_riser_spawn_list()) == FRAME_LIST_ENDED) {
            to = object_find_free(0x30, 0x40);
            if (to >= 0) {
                object_start_at_place(SPAWN_KIND, slot, (unsigned)to);
                g.objects[to].facing_left = o->facing_left;
            }
            o->state = RISER_APPEAR;
            o->substate = 0;
        }
        stop_at_wall(slot);
        break;
    case RISER_BOUNCE:
        if (o->substate != 0) {
            slide_to_stop(slot);
            break;
        }
        if ((object_stop_on_landing(slot, BOUNCE_HEIGHT, true, false) & PROBE_FLOOR) == 0)
            break;
        o->vx = stage9_riser_slide_vx(o->facing_left);
        if (r->bounces >= BOUNCES) {
            o->substate++;
            break;
        }
        o->vy = stage9_riser_bounce_vy(r->bounces);
        r->bounces++;
        break;
    case RISER_HOP:
        if (o->substate == 0) {
            o->vy = HOP_VY;
            o->substate++;
            break;
        }
        if ((object_px_y_in_screen(o) & 0xF0u) == DEBRIS_ROW)
            stage9_sound_then_debris(slot);
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        frame_by_rise(slot);
        break;
    case RISER_FALL:
        stage9_fall_list_then_clear(slot);
        break;
    default:
        break;
    }
}
