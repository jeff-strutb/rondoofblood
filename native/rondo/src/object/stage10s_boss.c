/*
 * stage10s_boss.c: stage 10's secret route's boss, kind $25 in slot $10 (the record's PieceChannelByFrame10CB, sectors 10CB and
 * 10CC), written from the overlay's bytes on the disc ($B17B to $BE30). It rises from below the screen with its scripts, roars and
 * leaves upward; then flies about the screen at eight points sending bats (kind $26), and dives at the player scattering chips (kind
 * $28) when struck. Weakened, it sinks out, comes in from above, breathes spores (kind $27) and swings (kinds $2B and $2C), and comes
 * down to walk with its arms (kind $2D in slots $11 and $12), leaping, stomping, crouching and screaming seekers (kind $2E). Dead it
 * falls apart (kinds $2F and $30, chips), dissolves and becomes the stage's pickup (kind $29).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage10s_tables.h"
#include "math/math.h"
#include "object/stage10s.h"
#include "object/stage5_level.h"
#include "player/player.h"
#include "system/channels.h"
#include "video/video.h"

#define KIND_SELF_CUEING 0xA5           /* the kind byte whose frames cue channel 5 */
#define KIND_BAT 0x26
#define KIND_SPORE 0x27
#define KIND_CHIP 0x28
#define KIND_SWING_A 0x2B
#define KIND_SWING_B 0x2C
#define KIND_ARM 0x2D
#define KIND_SEEKER 0x2E
#define KIND_HALF_A 0x2F
#define KIND_HALF_B 0x30
#define KIND_PICKUP 0x29
#define ARM_SLOT 0x11u
#define ARMED_ARM_SLOT 0x12u
#define DAMAGING_HIT 5
#define DEAD_FLAG 0x80u
#define HIT_ON 2
#define LAND_HEIGHT 4
#define SCRIPT_KIND 1

#define DISSOLVE_FIRST 0u               /* the first pattern its dissolve walks (the reference's WorkByteA) */
#define DISSOLVE_END 0x0Eu              /* one past the last (WorkByteB) */
#define RISE_SPEED_UP (-0x0400)         /* its Y speed leaving upward after its bob */
#define LEAP_VY (-0x01C0)
#define STOMP_VY (-0x0800)

enum { STATE_START, STATE_RISE, STATE_FLY, STATE_DIVE, STATE_DESCEND, STATE_GROUND, STATE_DEAD };

typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counts every frame */
    uint8_t wait;
    uint8_t count;                      /* its cue count while rising; its walk's count on the ground */
    uint8_t angle;                      /* its heading in flight; its sway on the ground */
    uint16_t speed;                     /* its flight's speed, 8.8 */
    uint8_t target;                     /* the point (0 to 7) it flies at */
    uint8_t retarget;                   /* frames before it picks another */
    uint8_t quiet;                      /* 1 once dying: its frames cue nothing */
    uint8_t bat_wait;
    uint8_t zone;                       /* where it stands on the level: 0 the middle, 1 near an edge, 2 at one */
    uint8_t side;                       /* which half of the level (1 the right) */
    uint8_t dissolve;                   /* its dissolve's step (0 to $3F) */
} Stage10sBoss;
OBJECT_OWN_FITS(Stage10sBoss);

static Stage10sBoss *own(unsigned slot)
{
    return OBJECT_OWN(Stage10sBoss, &g.objects[slot]);
}

/* A state or substate the routine has no handler for stops the run with a message. */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u has no handler (the table has entries up to %u)\n", routine, what, value, limit);
    exit(1);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static FrameStep step(unsigned slot, Stage10sBossList list)
{
    return object_play_list(slot, stage10s_boss_list(list));
}

static void set_y(Object *o, uint16_t pixel)
{
    object_set_px_y(o, pixel);      /* the whole pixel, the fraction kept */
}

static void set_x(Object *o, uint16_t pixel)
{
    object_set_px_x(o, pixel);      /* the whole pixel, the fraction kept */
}

static uint8_t angle_to(unsigned slot, uint16_t x, uint16_t y)
{
    const Object *o = &g.objects[slot];

    return angle_between(object_px_x(o), object_px_y(o), x, y);
}

static uint8_t angle_to_player(unsigned slot)
{
    const Object *p = &g.objects[PLAYER_SLOT];

    return angle_to(slot, object_px_x(p), object_px_y(p));
}

static void start_with_facing(uint8_t kind, unsigned slot, unsigned to)
{
    object_start_at_place(kind, slot, to);
    g.objects[to].facing_left = g.objects[slot].facing_left;
}

/* The first empty slot of [first, end), or -1. */
static int first_empty(unsigned first, unsigned end)
{
    for (unsigned n = first; n < end; n++) {
        if (g.objects[n].kind == 0)
            return (int)n;
    }
    return -1;
}

/* @routine 10CC:202: low on its first screen (Y $90 on) it lands (4 high, moving): true when it did; else it falls ($38 a frame,
   held at 7) and moves. */
static bool fall_or_land(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_y_screen(o) == 0 && object_px_y_in_screen(o) >= 0x90)
        return (object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) != 0;
    object_apply_gravity(slot);
    object_apply_velocity(slot);
    return false;
}

/* ---- state 1: it rises and leaves ---- */

/* @routine 10CB:383: while its count runs, at the counts its table names a script ($83 on) in slot 5. */
static void rise_cues(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBoss *b = own(slot);
    uint8_t now;

    if (o->frame == 0 || (b->count & 0x80u) != 0)
        return;
    now = b->count++;
    for (unsigned n = 0; n < 0x16; n++) {
        if (now == stage10s_boss_rise_cue(n)) {
            script_slot_start(5, SCRIPT_KIND, (uint8_t)(n + 0x83u));
            return;
        }
    }
}

/* @routine 10CB:3ED: the roar's cues ($98 on). */
static void roar_cues(unsigned slot)
{
    Stage10sBoss *b = own(slot);
    uint8_t now;

    if ((b->count & 0x80u) != 0)
        return;
    now = b->count++;
    for (unsigned n = 0; n < 8; n++) {
        if (now == stage10s_boss_roar_cue(n)) {
            script_slot_start(5, SCRIPT_KIND, (uint8_t)(n + 0x98u));
            return;
        }
    }
}

static void rise(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBoss *b = own(slot);

    switch (o->substate) {
    case 0:                             /* @routine 10CB:2CB: with the camera off mode $18, slot $4E emptied, a wait of $40 */
        if (g.camera_mode == 0x18)
            break;
        object_clear(0x4E);
        b->wait = 0x40;
        o->substate++;
        break;
    case 1:                             /* @routine 10CB:2E0: then script 0 alone in slot 3, sound $E4, band $81, raster stage 4 */
        if (--b->wait != 0)
            break;
        (void)script_slot_start_sole(3, 0);
        sound_play(0xE4);
        o->scroll_band = 0x81;
        b->wait = 0x60;
        g.raster_stage = 4;
        o->substate++;
        break;
    case 2:                             /* @routine 10CB:304: its rise's list cueing; at its end sound $46 */
        rise_cues(slot);
        if (step(slot, S10B_LIST_RISE) != FRAME_LIST_ENDED)
            break;
        sound_play(0x46);
        b->count = 0;
        o->substate++;
        break;
    case 3:                             /* @routine 10CB:3BE: its roar's list cueing */
        roar_cues(slot);
        if (step(slot, S10B_LIST_ROAR) == FRAME_LIST_ENDED)
            o->substate++;
        break;
    case 4:                             /* @routine 10CB:415: it rises faster ($10 a frame) to the screen above, then drops in */
        object_apply_velocity_y(slot);
        o->vy = (int16_t)(o->vy - 0x10);
        if (object_y_screen(o) != 0xFE)
            break;
        sound_play(0xE7);
        o->scroll_band = 0x80;
        o->frame = 0x1D;
        set_x(o, 0x0000);
        set_y(o, 0xFFE0);
        object_set_vy_whole(o, 0x06);
        object_set_vx_whole(o, 0x04);
        o->substate++;
        break;
    case 5:                             /* @routine 10CB:45F: it arcs in ($30 a frame up); rising, its list; at its end the fight */
        object_apply_velocity(slot);
        o->vy = (int16_t)(o->vy - 0x30);
        if (o->vy >= 0)
            break;
        if (step(slot, S10B_LIST_LEAVE) != FRAME_LIST_ENDED)
            break;
        g.stage_flags |= 0x10u;
        sound_command_stop();
        g.stage_flags &= (uint8_t)~0x18u;
        music_track_again();
        g.stage_flags |= 0x04u;
        g.raster_stage = 0;
        o->hitbox_on = HIT_ON;
        restart_list(o);
        o->state++;
        o->substate = 0;
        break;
    case 6:                             /* @routine 10CB:4A9: nothing */
        break;
    default:
        /* JumpByPhaseTable10CB2AB's table at $B2BD on the disc (sector $10C9): seven words ($B2CB $B2E0 $B304 $B3BE $B415 $B45F $B4A9), the
           first handler's code follows */
        stop_unhandled("stage10s_kind_25", "rise substate", o->substate, 6);
    }
}

/* ---- states 2 and 3: its flight ---- */

/* @routine 10CB:5AB: every $1E frames a bat (kind $26) in the first empty slot of $18 to $1F. */
static void send_bat(unsigned slot)
{
    Stage10sBoss *b = own(slot);
    int to;

    if (b->bat_wait != 0) {
        b->bat_wait--;
        return;
    }
    b->bat_wait = 0x1E;
    to = first_empty(0x18, 0x20);
    if (to < 0)
        return;
    object_clear((unsigned)to);
    object_start_at_place(KIND_BAT, slot, (unsigned)to);
}

/* @routine 10CB:4B3: it flies at one of eight points (another every $30 to $6F frames), turning 4 at a time, speeding up ($10 a
   frame, to $0240) when aimed within 4, else slowing to $00E0; a damaging hit sends it diving. */
static void fly(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBoss *b = own(slot);
    uint8_t target;

    (void)step(slot, S10B_LIST_FLY);
    if (o->hit_taken >= DAMAGING_HIT) {
        o->state++;
        o->substate = 0;
        return;
    }
    send_bat(slot);
    if (b->retarget == 0) {
        b->retarget = (uint8_t)((next_random(&g.random) & 0x3Fu) + 0x30u);
        b->target = (uint8_t)(next_random(&g.random) & 0x07u);
    }
    b->retarget--;
    object_set_velocity_from_angle(o, b->angle, b->speed);
    object_apply_velocity(slot);
    target = angle_to(slot, stage10s_boss_target_x(b->target), stage10s_boss_target_y(b->target));
    b->angle = (uint8_t)(turn_angle_toward(b->angle, target, 4) & 0xFCu);
    if ((uint8_t)(b->angle - target + 4u) < 8) {
        /* the reference tests the speed's high byte (work_h) and its low byte (work_i) each, as unsigned bytes (not one compare: from
           $0400, set below, it climbs to $0440 before this cuts it back to $0240) */
        if ((uint8_t)step_whole((int16_t)b->speed) >= 2u && step_fraction((int16_t)b->speed) >= 0x40u) {
            b->speed = 0x0240;
            return;
        }
        b->speed = (uint16_t)(b->speed + 0x10u);
        return;
    }
    if (b->speed < 0x00E0u)             /* whole part 0 and fraction under $E0: one compare */
        return;
    b->speed = (uint16_t)(b->speed - 0x10u);
}

/* @routine 10CB:5CF: struck in flight: weakened (under $28) it stops being hit-tested and sinks out (state 4); else sound $E9 and a
   dive away from the player at speed 4, slowing $10 a frame, a chip (kind $28) every fourth frame; at the dive's end it flies. */
static void dive(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBoss *b = own(slot);
    int to;

    if (o->substate == 0) {
        if (o->health < 0x28) {
            o->hitbox_on = 0;
            o->state++;
            o->substate = 0;
            return;
        }
        sound_play(0xE9);
        b->angle = (uint8_t)(angle_to_player(slot) + 0x80u);
        b->speed = 0x0400;
        restart_list(o);
        o->substate++;
        return;
    }
    if (step(slot, S10B_LIST_DIVE) == FRAME_LIST_ENDED) {
        o->state--;
        o->substate = 0;
        return;
    }
    if ((b->frames & 0x03u) == 0) {
        to = object_find_free(0x30, 0x40);
        if (to >= 0)
            object_start_at_place(KIND_CHIP, slot, (unsigned)to);
    }
    object_set_velocity_from_angle(o, b->angle, b->speed);
    object_apply_velocity(slot);
    b->speed = (uint16_t)(b->speed - 0x10u);
}

/* ---- state 4: it comes in from above ---- */

static void descend(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBoss *b = own(slot);
    FrameStep s;
    int to;

    switch (o->substate) {
    case 0:                             /* @routine 10CB:680: its sinking list, then still */
        if (step(slot, S10B_LIST_SINK) != FRAME_LIST_ENDED)
            break;
        o->vy = 0;
        o->substate++;
        break;
    case 1:                             /* @routine 10CB:6B6: it rises ($18 a frame) to the screen above, then comes in at X $70 */
        object_apply_velocity_y(slot);
        o->vy = (int16_t)(o->vy - 0x18);
        if (object_y_screen(o) != 0xFE)
            break;
        o->scroll_band = 0x81;
        g.raster_stage = 4;
        set_x(o, 0x0070);
        set_y(o, 0xFFC0);
        o->vx = 0x0030;
        o->vy = 0x0400;
        o->substate++;
        break;
    case 2:                             /* @routine 10CB:702: its coming-in list, slowing $10 a frame */
        if (step(slot, S10B_LIST_COME_IN) == FRAME_LIST_ENDED) {
            o->substate++;
            break;
        }
        object_apply_velocity(slot);
        o->vy = (int16_t)(o->vy - 0x10);
        break;
    case 3:                             /* @routine 10CB:72F: the player struck down (his state 9): it is struck; else it breathes
                                           spores (kind $27, sound $1E) at frame $4F in the first empty slot of $30 to $33 */
        if (g.objects[PLAYER_SLOT].state == 9) {
            restart_list(o);
            o->substate = 5;
            break;
        }
        s = step(slot, S10B_LIST_BREATHE);
        if (s == FRAME_LIST_ENDED) {
            o->substate++;
            break;
        }
        if (s == FRAME_HELD || o->frame != 0x4F)
            break;
        to = first_empty(0x30, 0x34);
        if (to < 0)
            break;
        object_clear((unsigned)to);
        object_start_at_place(KIND_SPORE, slot, (unsigned)to);
        sound_play(0x1E);
        break;
    case 4:                             /* @routine 10CB:7A2: its swing: at frame $58 kind $2B in slot $30, at $5C sound $E5 and kind
                                           $2C in slot $11; at its end still, to its leaving */
        s = step(slot, S10B_LIST_SWING);
        if (s == FRAME_LIST_ENDED) {
            o->vy = 0;
            b->angle = 0;
            o->substate = 6;
            break;
        }
        if (s == FRAME_HELD)
            break;
        if (o->frame == 0x58) {
            object_clear(0x30);
            object_start_at_place(KIND_SWING_A, slot, 0x30);
        } else if (o->frame == 0x5C) {
            sound_play(0xE5);
            object_clear(ARM_SLOT);
            object_start_at_place(KIND_SWING_B, slot, ARM_SLOT);
        }
        break;
    case 5:                             /* @routine 10CC:001: struck's list, then it breathes again */
        if (step(slot, S10B_LIST_STRUCK) == FRAME_LIST_ENDED)
            o->substate = 3;
        break;
    case 6:                             /* @routine 10CC:02D: it bobs ($30 by the cosine of its sway) on its leaving list; then up */
        o->vy = scale_by_cosine(b->angle, 0x0030);
        object_apply_velocity_y(slot);
        b->angle = (uint8_t)(b->angle + 2u);
        if (step(slot, S10B_LIST_LEAVE_AGAIN) != FRAME_LIST_ENDED)
            break;
        o->vy = RISE_SPEED_UP;
        o->substate++;
        break;
    case 7:                             /* @routine 10CC:0C9: at the screen above it comes down at X $C0 or $40, frame $98 */
        object_apply_velocity_y(slot);
        if (object_y_screen(o) != 0xFE)
            break;
        o->scroll_band = 0x80;
        g.raster_stage = 0;
        set_x(o, stage10s_boss_landing_x((scroll_level_x(0) >> 10) & 1u));      /* bit 2 of the scroll's screen */
        set_y(o, 0xFFC0);
        o->frame = 0x98;
        o->state = STATE_GROUND;
        g.raster_stage = 0;
        o->vy = 0;
        o->substate = 0;
        break;
    default:
        /* JumpByPhaseTable10CB65E's table at $B670 on the disc: eight words ($B680 .. $B8C9), the first handler's code follows */
        stop_unhandled("stage10s_kind_25", "descend substate", o->substate, 7);
    }
}

/* ---- state 5: on the ground ---- */

/* @routine 10CC:136: its hitbox by its frame from $94. */
static void ground_hitbox(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBox box = stage10s_boss_box((uint8_t)(o->frame - 0x94u));

    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/* @routine 10CC:273: every $30 frames a bat (kind $26, armed) in the first empty slot of $18 to $1A. */
static void send_armed_bat(unsigned slot)
{
    Stage10sBoss *b = own(slot);
    int to;

    if (b->bat_wait != 0) {
        b->bat_wait--;
        return;
    }
    b->bat_wait = 0x30;
    to = first_empty(0x18, 0x1B);
    if (to < 0)
        return;
    object_clear((unsigned)to);
    object_start_at_place(KIND_BAT, slot, (unsigned)to);
    g.objects[to].start_arg = 1;
}

/* @routine 10CC:29C: where it stands on the level: its side (the right half from $0480) and its zone (2 within $20 of the level's
   ends at $0400 and $0500, 1 at the edges of its middle). */
static void find_zone(unsigned slot)
{
    const Object *o = &g.objects[slot];
    Stage10sBoss *b = own(slot);
    uint16_t x = (uint16_t)(object_px_x(o) + scroll_level_x(0));

    /* The reference adds the object's low byte to the scroll's low byte and carries into the screen bytes, so its sum is this 16-bit
       sum exactly; it then tests the sum's screen byte (5 and up, below 4, else 4) and its low byte (calls_b45.c SideOfLevelEnds10CC). */
    uint8_t screen = level_screen(x);
    uint8_t low = level_in_screen(x);

    if (screen >= 0x05) {
        b->side = 1;
        b->zone = low >= 0x20 ? 2 : 1;
    } else if (screen < 0x04) {
        b->side = 0;
        b->zone = low < 0xE0 ? 2 : 1;
    } else if (low >= 0x80) {
        b->side = 1;
        b->zone = low < 0xE0 ? 0 : 1;
    } else {
        b->side = 0;
        b->zone = low >= 0x20 ? 0 : 1;
    }
}

/* @routine 10CC:2F9: its walk: in the middle swaying ($50 by the cosine of its sway, turning 2 a frame) about its walking speed, else
   at its walking speed; it stands on the floor. */
static void walk_step(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBoss *b = own(slot);
    int16_t sway = 0;

    if (b->zone == 0) {
        sway = scale_by_cosine(b->angle, 0x0050);
        b->angle = (uint8_t)(b->angle + 2u);
    }
    o->vx = (int16_t)(sway + stage10s_boss_walk_vx(o->facing_left));
    (void)object_stop_on_landing(slot, LAND_HEIGHT, true, false);
}

/* @routine 10CC:350: its armed arm (slot $12) struck by a hit of 6 or 9. */
static bool arm_struck(void)
{
    uint8_t hit = g.objects[ARMED_ARM_SLOT].hit_taken;

    return hit == 6 || hit == 9;
}

/*
 * @routine 10CC:10D CheckThenJump10CC10D
 */
static void ground(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBoss *b = own(slot);
    FrameStep s;

    ground_hitbox(slot);
    switch (o->substate) {
    case 0:                             /* @routine 10CC:1C0: landed: its arms in slots $11 and $12 (the second armed), its touch */
        if (!fall_or_land(slot))
            break;
        object_clear(ARM_SLOT);
        object_start_at_place(KIND_ARM, slot, ARM_SLOT);
        object_clear(ARMED_ARM_SLOT);
        object_start_at_place(KIND_ARM, slot, ARMED_ARM_SLOT);
        g.objects[ARMED_ARM_SLOT].start_arg = 1;
        o->damage_row = 3;
        o->hitbox_on = HIT_ON;
        o->touch_hit = 2;
        o->touch_value = 0x16;
        o->pace = 0x87;
        b->angle = 0;
        b->count = 0x80;
        o->substate++;
        break;
    case 1:                             /* @routine 10CC:21C: it walks at the player for its count, then crouches; its armed arm
                                           struck, it screams; a damaging hit makes it leap */
        if (b->count == 0) {
            b->count = 0x60;
            o->substate = 8;
            break;
        }
        b->count--;
        if (arm_struck()) {
            sound_play(0x46);
            restart_list(o);
            o->substate = 7;
            break;
        }
        if (o->hit_taken >= DAMAGING_HIT) {
            o->substate++;
            break;
        }
        send_armed_bat(slot);
        o->facing_left = object_left_of_player(slot);
        (void)step(slot, S10B_LIST_WALK);
        walk_step(slot);
        break;
    case 2:                             /* @routine 10CC:35F: a leap away (its count halved) */
        b->count >>= 1;
        restart_list(o);
        o->vx = stage10s_boss_leap_vx(o->facing_left);
        o->vy = LEAP_VY;
        o->substate++;
        break;
    case 3:                             /* @routine 10CC:38F: at a level's end it stomps; else its leap's list to the floor */
        find_zone(slot);
        if (b->zone == 2) {
            o->substate = 4;
            break;
        }
        (void)step(slot, S10B_LIST_LEAP);
        if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) == 0)
            break;
        restart_list(o);
        o->substate = 1;
        break;
    case 4:                             /* @routine 10CC:3CA: the stomp: sound $E8, script $B0 in slot 8, straight up $20 frames */
        sound_play(0xE8);
        script_slot_start(8, SCRIPT_KIND, 0xB0);
        restart_list(o);
        o->vx = 0;
        o->vy = STOMP_VY;
        b->wait = 0x20;
        o->frame = 0x98;
        o->substate++;
        break;
    case 5:                             /* @routine 10CC:3FA: it rises and falls; then sound $45 and a jump back toward the middle */
        object_apply_gravity(slot);
        object_apply_velocity(slot);
        if (--b->wait != 0)
            break;
        sound_play(0x45);
        o->vx = stage10s_boss_stomp_vx(b->side);
        o->vy = 0x0200;
        o->substate++;
        break;
    case 6:                             /* @routine 10CC:42B: the stomp's list to the floor, then script $AF in slot 8, walking */
        (void)step(slot, S10B_LIST_STOMP);
        if (!fall_or_land(slot))
            break;
        script_slot_start(8, SCRIPT_KIND, 0xAF);
        restart_list(o);
        o->substate = 1;
        break;
    case 7:                             /* @routine 10CC:499: its scream: at the list's third pair raster stage 3 and six seekers
                                           (kind $2E in slots $13 to $18, sound $E5 each); at its end walking */
        s = step(slot, S10B_LIST_SCREAM);
        if (s == FRAME_LIST_ENDED) {
            g.raster_stage = 0;
            o->substate = 1;
            break;
        }
        if (s == FRAME_HELD || o->anim_step != 2)
            break;
        g.raster_stage = 3;
        for (unsigned to = 0x13; to < 0x19; to++) {
            object_clear(to);
            start_with_facing(KIND_SEEKER, slot, to);
            sound_play(0xE5);
        }
        break;
    case 8:                             /* @routine 10CC:455: sound $44, its crouch */
        sound_play(0x44);
        restart_list(o);
        o->substate++;
        break;
    case 9:                             /* @routine 10CC:468: the crouch's list, then walking */
        if (step(slot, S10B_LIST_CROUCH) == FRAME_LIST_ENDED)
            o->substate = 1;
        break;
    default:
        /* CheckThenJump10CC10D's table at $B922 on the disc: ten words ($B9C0 .. $BC68), the check's code at $B936 follows */
        stop_unhandled("stage10s_kind_25", "ground substate", o->substate, 9);
    }
}

/* ---- state 6: dead ---- */

/* @routine 10CA:272 and 10CA:29D (the overlay's mask and pattern routines at $AA72 and $AA9D, stage 8 secret's byte for byte): of
   each pattern's 64 words, every fourth from the row the step's high bits name loses the bit its low bits name; the patterns walked
   walked are DISSOLVE_FIRST up to DISSOLVE_END. */
static void dissolve(uint8_t step_now)
{
    unsigned row = step_now >> 4;
    uint16_t mask = (uint16_t)~(1u << (step_now & 0x0Fu));
    uint8_t pattern = DISSOLVE_FIRST;

    do {
        for (unsigned n = 0; n < STAGE10S_BOSS_PATTERN_WORDS; n++) {
            TileWord at;
            uint16_t word;

            if ((n & 3u) != row)
                continue;
            at = stage10s_boss_pattern_word(pattern, n);
            word = (uint16_t)(tile_word(at.tile, at.word) & mask);
            tile_words_put(at.tile, at.word, &word, 1);
        }
        pattern++;
    } while (pattern < DISSOLVE_END);
}

static void dead(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBoss *b = own(slot);
    FrameStep s;
    int to;

    switch (o->substate) {
    case 0:                             /* @routine 10CC:4FD: sound $E6, no longer hit-tested, raster stage 3 */
        sound_play(0xE6);
        o->hitbox_on = 0;
        g.raster_stage = 3;
        b->wait = 0x40;
        o->substate++;
        break;
    case 1:                             /* @routine 10CC:512: landed, frame $9C and its halves (kinds $2F and $30 in slots $11, $12) */
        if (!fall_or_land(slot))
            break;
        o->frame = 0x9C;
        object_clear(ARM_SLOT);
        start_with_facing(KIND_HALF_A, slot, ARM_SLOT);
        object_clear(ARMED_ARM_SLOT);
        object_start_at_place(KIND_HALF_B, slot, ARMED_ARM_SLOT);
        o->substate++;
        break;
    case 2:                             /* @routine 10CC:539: when the second half falls below it */
        if (object_y_screen(&g.objects[ARMED_ARM_SLOT]) != 0
            || object_px_y_in_screen(o) >= object_px_y_in_screen(&g.objects[ARMED_ARM_SLOT]))
            break;
        restart_list(o);
        o->substate++;
        break;
    case 3:                             /* @routine 10CC:550: its fall's list, a chip every fourth frame at its first pair */
        s = step(slot, S10B_LIST_FALL);
        if (s == FRAME_LIST_ENDED) {
            b->quiet = 1;
            b->wait = 0xB0;
            o->substate++;
            break;
        }
        if (o->anim_step != 1 || (b->frames & 0x03u) != 0)
            break;
        to = first_empty(0x13, 0x20);
        if (to < 0)
            break;
        start_with_facing(KIND_CHIP, slot, (unsigned)to);
        g.objects[to].start_arg = 1;
        break;
    case 4:                             /* @routine 10CC:5BA: it dissolves patterns 0 to $0D every other frame; then the pickup */
        if ((b->frames & 0x01u) == 0) { /* @routine 10CC:5E1 */
            dissolve(b->dissolve);
            b->dissolve = (uint8_t)((b->dissolve + 0x13u) & 0x3Fu);
        }
        if (--b->wait != 0)
            break;
        o->vx = 0;
        o->vy = 0;
        o->kind = KIND_PICKUP;
        o->state = 0;
        break;
    default:
        /* JumpByPhaseTable10CC4E1's table at $BCF3 on the disc: five words ($BCFD $BD12 $BD39 $BD50 $BDBA), the first handler's code follows */
        stop_unhandled("stage10s_kind_25", "dead substate", o->substate, 4);
    }
}

/*
 * @routine 10CB:17B PieceChannelByFrame10CB
 * WHAT IT DOES: Counts its frames, goes to its death when dead, runs its state (the table at $B27F); then as kind $A5 and not dying,
 * its frame cues its list on channel 5.
 * WAITS: no.
 */
void stage10s_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBoss *b = own(slot);
    uint8_t cue;

    b->frames++;
    if (o->state < STATE_DEAD && (o->hit_status & DEAD_FLAG) != 0) {    /* @routine 10CB:256 */
        o->state = STATE_DEAD;
        o->substate = 0;
    }
    switch (o->state) {
    case STATE_START:                   /* @routine 10CB:28D: its record below the screen (Y $FFC0); scripts $82 and $AF */
        (void)object_load_record(slot);
        set_y(o, 0xFFC0);
        script_slot_start(5, SCRIPT_KIND, 0x82);
        script_slot_start(8, SCRIPT_KIND, 0xAF);
        break;
    case STATE_RISE: rise(slot); break;
    case STATE_FLY: fly(slot); break;
    case STATE_DIVE: dive(slot); break;
    case STATE_DESCEND: descend(slot); break;
    case STATE_GROUND: ground(slot); break;
    case STATE_DEAD: dead(slot); break;
    default:
        /* JumpByStateTable10CB26D's table at $B27F on the disc: seven words ($B28D .. $BCE1), the first handler's code follows */
        stop_unhandled("stage10s_kind_25", "state", o->state, STATE_DEAD);
    }
    if (o->kind != KIND_SELF_CUEING || b->quiet != 0 || o->frame == 0)
        return;
    cue = stage10s_boss_cue((uint8_t)(o->frame - 1u));
    if (cue != 0)
        list_channel_start(5, LIST_KIND_ONCE, (uint8_t)(cue + 0x81u));
}
