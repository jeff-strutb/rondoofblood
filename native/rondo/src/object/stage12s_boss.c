/*
 * stage12s_boss.c: stage 12's secret route's boss, kind $3C in slot $10 (the record's ChannelByFrameBoss13FB, sectors 13FB and 13FC),
 * written from the reference C. It drops in at the scroll's fourth screen with its follower (kind
 * $3D in slot $11), spits scatterers (kind $3E) and calls its twins (kinds $3F and $40 in slots $11 and $12); then it paces before
 * the player, roaring (sounds $7F to $81, the core kind $42 in slot $13 on the third), and when struck or approached leaps over him
 * leaving after-images (kind $41) or hops. Dead it drifts to the room's middle, sends the core above the player, burns while its
 * twins live, rises glowing, dissolves and becomes the stage's pickup (kind $43).
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage12s_tables.h"
#include "math/math.h"
#include "object/stage12s.h"
#include "object/stage5_level.h"
#include "player/player.h"
#include "system/channels.h"
#include "video/video.h"

/* A state or substate past the last entry of the routine's jump table (the original runs the bytes after the table): the run stops. */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned last)
{
    fprintf(stderr, "rondo: %s: %s %u has no handler (the table has entries up to %u)\n", routine, what, value, last);
    exit(1);
}

#define KIND_SELF_CUEING 0xBC           /* the kind byte whose frames cue channel 5 */
#define KIND_FOLLOWER 0x3D
#define KIND_SCATTER 0x3E
#define KIND_TWIN_A 0x3F
#define KIND_TWIN_B 0x40
#define KIND_IMAGE 0x41
#define KIND_CORE 0x42
#define KIND_PICKUP 0x43
#define TWIN_A_SLOT 0x11u
#define TWIN_B_SLOT 0x12u
#define CORE_SLOT 0x13u
#define DEAD_FLAG 0x80u
#define HIT_ON 2
#define START_Y (-0x40)                 /* above the screen */
#define FLOOR_Y 0xA8
#define LAND_HEIGHT 4
#define SCRIPT_KIND 1
#define RASTER_EFFECT 0x0B
#define RASTER_ARG 0xBF

enum { STATE_START, STATE_ENTER, STATE_PACE, STATE_LEAP, STATE_ROAR, STATE_DEAD };

static Stage12sBoss *own(unsigned slot)
{
    return OBJECT_OWN(Stage12sBoss, &g.objects[slot]);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static FrameStep step(unsigned slot, Stage12sBossList list)
{
    return object_play_list(slot, stage12s_boss_list(list));
}

static void to_state(Object *o, uint8_t state)
{
    o->state = state;
    o->substate = 0;
}

static void raster_on(void)
{
    g.raster_effect = RASTER_EFFECT;
    g.raster_arg = RASTER_ARG;
}

static void set_vx(unsigned slot, int16_t vx)
{
    g.objects[slot].vx = vx;
}

static uint16_t level_x(const Object *o)
{
    return (uint16_t)(object_px_x(o) + scroll_level_x(0));
}

/* @routine 13FB:493 (from 13FB:48C at list step $12): every other count a scatterer (kind $3E) in a free slot from $30: its slot,
   or -1. */
static int spit(unsigned slot)
{
    int to;

    if ((g.wave_counter & 0x01u) != 0)
        return -1;
    to = object_find_free(0x30, 0x40);
    if (to >= 0)
        object_start_at_place(KIND_SCATTER, slot, (unsigned)to);
    return to;
}

/* @routine 13FB:48C: at list step $12, spit. */
static int spit_at_step(unsigned slot)
{
    if (g.objects[slot].anim_step != 0x12)
        return -1;
    return spit(slot);
}

/* @routine 13FB:6CC: it moves, falls and probes; at the floor's Y $A8 it stands, still: true. */
static bool fall_to_floor(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity(slot);
    object_apply_gravity(slot);
    (void)object_probe_terrain(0x22, slot, LAND_HEIGHT, PROBE_LOOK_PLAIN);
    /* the original tests and writes the Y's low byte alone (calls_b7.c:748 FallProbeToA8_13FB: y_lo < $A8, then y_lo = $A8) */
    if (object_px_y_in_screen(o) < FLOOR_Y)
        return false;
    object_set_px_y_in_screen(o, FLOOR_Y);
    o->vy = 0;
    return true;
}

/* ---- every frame ---- */

/* @routine 13FB:2F5: dead before its death: no longer wary, its death. */
static void check_dead(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state >= STATE_DEAD || (o->hit_status & DEAD_FLAG) == 0)
        return;
    own(slot)->wary = 0;
    to_state(o, STATE_DEAD);
}

/* @routine 13FB:30F: wary, a hit, or the player within $50 for $18 frames, sends it leaping (hopping at random when it stands on the
   level's right half of screen 3); its pace wait halves. */
static void react(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sBoss *b = own(slot);
    uint16_t x;

    if (b->wary == 0)
        return;
    if (o->hit_taken == 0) {
        if (object_distance_x(slot).distance >= 0x50)
            return;
        if (++b->near_count < 0x18)
            return;
    }
    b->pace_wait >>= 1;
    b->hop = 0;
    if ((next_random(&g.random) & 0x01u) != 0) {
        x = level_x(o);
        if (x >= 0x0380u && x < 0x0400u)       /* the level's screen 3 with bit 7 of the low byte set */
            b->hop = 1;
    }
    restart_list(o);
    b->near_count = 0;
    to_state(o, STATE_LEAP);
}

/* ---- state 1: it comes on ---- */

/* @routine 13FB:4A7: at list step $13, at hold $10 twin A (kind $3F) in slot $11 and at $30 twin B (kind $40) in slot $12, each with
   sound $46. */
static void call_twins(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (o->anim_step != 0x13)
        return;
    if (o->anim_timer == 0x10) {
        sound_play(0x46);
        object_clear(TWIN_A_SLOT);
        object_start_at_place(KIND_TWIN_A, slot, TWIN_A_SLOT);
    } else if (o->anim_timer == 0x30) {
        sound_play(0x46);
        object_clear(TWIN_B_SLOT);
        object_start_at_place(KIND_TWIN_B, slot, TWIN_B_SLOT);
    }
}

static void enter(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sBoss *b = own(slot);

    switch (o->substate) {
    case 0:                             /* @routine 13FB:3BC: its follower (kind $3D) in slot $11 */
        object_clear(TWIN_A_SLOT);
        object_start_at_place(KIND_FOLLOWER, slot, TWIN_A_SLOT);
        o->substate++;
        break;
    case 1:                             /* @routine 13FB:3CA: at the scroll's fourth screen a wait of $40 */
        if (g.x_hi_screen[0] != 3)
            break;
        b->wait = 0x40;
        o->substate++;
        break;
    case 2:                             /* @routine 13FB:3DA: the scroll held to $0380; then the raster band and a fall */
        g.scroll_x_max = 0x0380;
        if (--b->wait != 0)
            break;
        raster_on();
        o->vy = 0x0100;
        o->substate++;
        break;
    case 3:                             /* @routine 13FB:3FF: it falls to the floor (sound $72), the band off */
        object_apply_velocity_y(slot);
        /* Y screen 0 and the Y low byte at the floor or below (calls_b*.c LandAtA8_13FB: y_hi != 0 or y_lo < $A8 stays): the whole pixel FLOOR_Y to $00FF */
        if (object_px_y(o) < FLOOR_Y || object_px_y(o) >= 0x0100u)
            break;
        sound_play(0x72);
        object_set_px_y_in_screen(o, FLOOR_Y);     /* the original writes the Y's low byte alone */
        g.raster_effect = 0;
        g.raster_arg = 0;
        o->substate++;
        break;
    case 4:                             /* @routine 13FB:420: its entry spitting and calling its twins; then the fight */
        (void)spit_at_step(slot);
        call_twins(slot);
        if (step(slot, S12B_LIST_ENTER) != FRAME_LIST_ENDED)
            break;
        g.stage_flags |= 0x10u;
        sound_fade_music();
        g.stage_flags &= (uint8_t)~0x18u;
        music_track(3, true);
        g.stage_flags |= 0x04u;
        o->hitbox_on = HIT_ON;
        to_state(o, STATE_PACE);
        break;
    default:
        stop_unhandled("stage12s_boss enter (JumpByPhaseTable13FB3A0, table $B3B2)", "substate", o->substate, 4);
    }
}

/* ---- state 2: it paces ---- */

/* @routine 13FB:525: its pace's list; each new frame a step along its direction, turning at a wall. */
static void pace_step(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned side;

    if (step(slot, S12B_LIST_WALK) != FRAME_CHANGED)
        return;
    set_vx(slot, stage12s_boss_walk_vx(own(slot)->direction));
    object_apply_velocity_x(slot);
    (void)object_probe_terrain(0x02, slot, LAND_HEIGHT, PROBE_LOOK_PLAIN);
    side = o->vx < 0 ? 0u : 2u;
    if (((g.tile_hit[side] | g.tile_hit[side + 1u]) & PROBE_WALL) == 0)
        return;
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
}

/* @routine 13FB:4D9: wary, it paces before the player (away when he is far off the screen, still at $60 or more); it faces him;
   while twin A is not in its state 3 its pace wait runs, then it roars. */
static void pace(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sBoss *b = own(slot);
    uint8_t distance;

    b->wary = 1;
    b->direction = o->facing_left;
    distance = object_distance_x(slot).distance;
    if (distance >= 0xFF) {
        b->direction ^= 1u;
        pace_step(slot);
    } else if (distance < 0x60) {
        pace_step(slot);
    }
    o->facing_left = object_left_of_player(slot);
    if (g.objects[TWIN_A_SLOT].state == 3)
        return;
    if (b->pace_wait != 0) {
        b->pace_wait--;
        return;
    }
    b->wary = 0;
    b->pace_wait = 0x40;
    to_state(o, STATE_ROAR);
}

/* ---- state 3: it leaps ---- */

/* @routine 13FB:63F: every other frame an after-image (kind $41) in a free slot from $30. */
static void after_image(unsigned slot)
{
    int to;

    if ((own(slot)->frames & 0x01u) != 0)
        return;
    to = object_find_free(0x30, 0x40);
    if (to >= 0)
        object_start_at_place(KIND_IMAGE, slot, (unsigned)to);
}

/*
 * @routine 13FB:57D BySubstate13FB
 */
static void leap(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sBoss *b = own(slot);

    b->wary = 0;
    switch (o->substate) {
    case 0:                             /* @routine 13FB:5A0: a hop or a leap */
        o->substate = b->hop != 0 ? 4 : 1;
        break;
    case 1:                             /* @routine 13FB:5AF: crouched, not hit-tested, a leap over the player */
        if (step(slot, S12B_LIST_CROUCH) != FRAME_LIST_ENDED)
            break;
        o->hitbox_on = 0;
        set_vx(slot, stage12s_boss_leap_vx(o->facing_left));
        o->vy = -0x0900;
        o->substate++;
        break;
    case 2:                             /* @routine 13FB:5EF: through the air leaving after-images ($80 a frame down); landed at the
                                           floor's Y it turns round, hittable */
        (void)step(slot, S12B_LIST_LEAP);
        after_image(slot);
        object_apply_velocity(slot);
        (void)object_probe_terrain(0x22, slot, LAND_HEIGHT, PROBE_LOOK_PLAIN);
        o->vy = (int16_t)(o->vy + 0x80);
        /* the original tests the Y's low byte alone (calls_b22.c:748 LeapUntilLand13FB: y_lo < $A8) */
        if (o->vy < 0 || object_px_y_in_screen(o) < FLOOR_Y)
            break;
        o->hitbox_on = HIT_ON;
        o->facing_left ^= 1u;
        restart_list(o);
        o->substate++;
        break;
    case 3:                             /* @routine 13FB:651: its landing, then it paces */
        if (step(slot, S12B_LIST_LAND) == FRAME_LIST_ENDED)
            to_state(o, STATE_PACE);
        break;
    case 4:                             /* @routine 13FB:678: crouched, a hop */
        if (step(slot, S12B_LIST_HOP_CROUCH) != FRAME_LIST_ENDED)
            break;
        set_vx(slot, stage12s_boss_hop_vx(o->facing_left));
        o->vy = -0x0400;
        o->substate++;
        break;
    case 5:                             /* @routine 13FB:6AB: the hop to the floor */
        (void)step(slot, S12B_LIST_HOP);
        if (!fall_to_floor(slot))
            break;
        restart_list(o);
        o->substate++;
        break;
    case 6:                             /* @routine 13FB:6F0: its landing, then it paces */
        if (step(slot, S12B_LIST_HOP_LAND) == FRAME_LIST_ENDED)
            to_state(o, STATE_PACE);
        break;
    default:
        stop_unhandled("stage12s_boss leap (BySubstate13FB, table $B592)", "substate", o->substate, 6);
    }
}

/* ---- state 4: it roars ---- */

static void roar(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sBoss *b = own(slot);
    FrameStep s;

    if (o->substate == 0) {             /* @routine 13FB:725: the roar's pick; on the third the core (kind $42) in slot $13 */
        b->roar = stage12s_boss_roar_pick(b->roars & 7u);
        if (b->roar == 3) {
            object_clear(CORE_SLOT);
            object_start_at_place(KIND_CORE, slot, CORE_SLOT);
        }
        b->roars++;
        o->substate++;
        return;
    }
    s = step(slot, S12B_LIST_ROAR);     /* @routine 13FB:74E */
    if (s == FRAME_LIST_ENDED) {
        to_state(o, STATE_PACE);
        return;
    }
    if (s == FRAME_HELD)
        return;
    if (o->anim_step == 0x0A)
        sound_play(stage12s_boss_roar_sound((uint8_t)(b->roar - 1u)));
    if (o->anim_step == 0x0B) {
        b->roar = 0;
        b->wary = 1;
    }
}

/* ---- state 5: dead ---- */

/* @routine 13FB:7CE: it drifts toward the room's middle ($3D to $43 on the level's screen 3), half a pixel a frame.
   @routine 13FB:7AF CheckThenJump13FB7AF */
static void drift_to_middle(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t x = level_x(o);

    /* the original tests the level X's screen byte against 3 and then its low byte alone (13FB:7CE): a low byte at or past $44 off screen 3,
       under $3D on it; no whole-value form gives that, so the two parts are read by name */
    if (level_screen(x) != 3) {
        if (level_in_screen(x) >= 0x44) {
            o->vx = -0x0080;
            object_apply_velocity_x(slot);
        }
    } else if (level_in_screen(x) < 0x3D) {
        o->vx = 0x0080;
        object_apply_velocity_x(slot);
    }
    o->vx = 0;
}

/* @routine 13FA:33A and 13FA:365 (the overlay's mask and pattern routines at $AB3A and $AB65, stage 8 secret's byte for byte): of
   each pattern's 64 words, every fourth from the row the step's high bits name loses the bit its low bits name; the patterns walked
   are g.dissolve_first up to g.dissolve_end. */
static void dissolve(uint8_t step_now)
{
    unsigned row = step_now >> 4;
    uint16_t mask = (uint16_t)~(1u << (step_now & 0x0Fu));
    uint8_t pattern = g.dissolve_first;

    do {
        for (unsigned n = 0; n < STAGE12S_BOSS_PATTERN_WORDS; n++) {
            TileWord at;
            uint16_t word;

            if ((n & 3u) != row)
                continue;
            at = stage12s_boss_pattern_word(pattern, n);
            word = (uint16_t)(tile_word(at.tile, at.word) & mask);
            tile_words_put(at.tile, at.word, &word, 1);
        }
        pattern++;
    } while (pattern < g.dissolve_end);
}

static void dead(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sBoss *b = own(slot);
    const Object *p = &g.objects[PLAYER_SLOT];
    Object *core;
    int to;

    drift_to_middle(slot);
    switch (o->substate) {
    case 0:                             /* @routine 13FC:00E: the core (kind $42, armed) in slot $13 at the player's X, Y $30; still */
        object_clear(CORE_SLOT);
        object_start_at_place(KIND_CORE, slot, CORE_SLOT);
        core = &g.objects[CORE_SLOT];
        object_set_px_x(core, object_px_x(p));      /* the player's pixel X, screen and low byte */
        object_set_px_y(core, 0x0030);              /* Y screen 0, low byte $30 */
        core->start_arg = 1;
        o->hitbox_on = 0;
        o->vx = 0;
        o->vy = 0;
        restart_list(o);
        o->substate++;
        break;
    case 1:                             /* @routine 13FC:04B: it falls to the floor on its list */
        (void)fall_to_floor(slot);
        if (step(slot, S12B_LIST_FALL) == FRAME_LIST_ENDED)
            o->substate++;
        break;
    case 2:                             /* @routine 13FC:070: it burns, spitting armed scatterers, until both twins are gone */
        (void)fall_to_floor(slot);
        to = spit(slot);
        if (to >= 0)
            g.objects[to].start_arg = 1;
        (void)step(slot, S12B_LIST_BURN);
        if ((g.objects[TWIN_A_SLOT].kind | g.objects[TWIN_B_SLOT].kind) != 0)
            break;
        restart_list(o);
        o->substate++;
        break;
    case 3:                             /* @routine 13FC:09F: its rising list, then the raster band, a wait of $C0, rising slowly */
        if (step(slot, S12B_LIST_RISE) != FRAME_LIST_ENDED)
            break;
        raster_on();
        b->wait = 0xC0;
        object_set_vy_fraction(o, 0x10);
        o->substate++;
        break;
    case 4:                             /* @routine 13FC:0C7: quiet, it dissolves patterns 0 to 5 every fourth frame, rising; then
                                           the pickup */
        b->quiet = 1;
        g.dissolve_first = 0;
        g.dissolve_end = 6;
        if ((b->frames & 0x03u) == 0) { /* @routine 13FC:0EA */
            dissolve(b->dissolve);
            b->dissolve = (uint8_t)((b->dissolve + 0x13u) & 0x3Fu);
        }
        object_apply_velocity_y(slot);
        if (--b->wait != 0)
            break;
        o->kind = KIND_PICKUP;
        o->state = 0;
        break;
    default:
        stop_unhandled("stage12s_boss dead (table $B7C4)", "substate", o->substate, 4);
    }
}

/*
 * @routine 13FB:2CA ChannelByFrameBoss13FB
 * WHAT IT DOES: Counts its frames, goes to its death when dead, leaps when wary and struck or crowded, runs its state (the table at
 * $B378); then as kind $BC and not dissolving, its frame cues its list on channel 5.
 * WAITS: no.
 */
void stage12s_kind_3c(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12sBoss *b = own(slot);

    b->frames++;
    check_dead(slot);
    react(slot);
    switch (o->state) {
    case STATE_START:                   /* @routine 13FB:384: its record above the screen (Y $FFC0), pace wait $80, script $90 */
        (void)object_load_record(slot);
        object_set_px_y(o, START_Y);
        b->pace_wait = 0x80;
        script_slot_start(4, SCRIPT_KIND, 0x90);
        break;
    case STATE_ENTER: enter(slot); break;
    case STATE_PACE: pace(slot); break;
    case STATE_LEAP: leap(slot); break;
    case STATE_ROAR: roar(slot); break;
    case STATE_DEAD: dead(slot); break;
    default: stop_unhandled("stage12s_boss (JumpByStateTable13FB366, table $B378)", "state", o->state, 5);
    }
    if (o->kind != KIND_SELF_CUEING || b->quiet != 0 || o->frame == 0)
        return;
    list_channel_start(5, LIST_KIND_ONCE, (uint8_t)(o->frame - 1u + 0x86u));
}
