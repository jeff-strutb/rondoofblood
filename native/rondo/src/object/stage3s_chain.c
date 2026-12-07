/*
 * stage3s_chain.c: stage 3's secret route's boss, a chain (the record's sectors 072B to 072D), written from the overlay's bytes on
 * the disc ($B348 to $B46D, $B76E to $BD8A, $BD8B to $C038): the head (kind $24, in slot $10), whose last 192 speeds its 22 segments
 * (kind $25, in the slots after it) follow, and the pieces it throws (kind $26). The original kept the speeds in four byte buffers
 * inside its overlay; they are g.chain_vx_history and g.chain_vy_history here.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio.h"
#include "data/stage3s_tables.h"
#include "math/math.h"
#include "object/stage3s.h"
#include "system/progress.h"
#include "video/video.h"

#define HEAD 0x10u                      /* the slot the head is in, which its segments and pieces read */
#define CHAIN_END 0x27u                 /* the head and its segments: slots $10 to $26 */
#define SEGMENTS 22u
#define HISTORY 192u
#define KIND_SEGMENT 0x25
#define KIND_THROWN 0x26
#define KIND_SPARK 0x2E
#define KIND_PICKUP 0x22
#define FREE_FIRST_SLOT 0x20u
#define FREE_END_SLOT 0x40u
#define DEAD_FLAG 0x80u
#define STATE_DEAD 3
#define FLASH_ATTR 0x86                 /* the head's attribute while it flashes from a hit */
#define BEHIND 0x80u                    /* sprite_flip bit 7: behind the background */
#define HIT_ON 2
#define EDGE_SOUND 0x23
#define DISSOLVE_STEP 0x13u             /* the dissolve advances by this each time, of DISSOLVE_PHASES */
#define DISSOLVE_PHASES 0x40u

/* The head's own state (its places 10 and 11 are the ones the hit code otherwise keeps the hit's kind and slot in). */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counts every frame */
    uint8_t thrown;                     /* pieces thrown in this throw */
    uint8_t unused[3];
    uint8_t mode;                       /* how its segments move (0 to 7) */
    uint8_t count;                      /* the wait of the step it is in */
    uint8_t picks;                      /* moves made: picks the next */
    uint8_t angle;                      /* its orbit's angle */
    uint8_t side;                       /* the side it came on from (0 or 1) */
    uint8_t layer_mask;                 /* bit 0: behind the background falling, bit 1: rising (in the band its segments test) */
    uint8_t dissolve;                   /* its dissolve's step (0 to $3F) */
} Stage3sChainHead;
OBJECT_OWN_FITS(Stage3sChainHead);

/* A segment's and a thrown piece's own state: its number. */
typedef OBJECT_OWN_VIEW {
    uint8_t index;
} Stage3sChainPart;
OBJECT_OWN_FITS(Stage3sChainPart);

static Stage3sChainHead *head_own(unsigned slot)
{
    return OBJECT_OWN(Stage3sChainHead, &g.objects[slot]);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static void add_vx(Object *o, int16_t add)
{
    o->vx = (int16_t)(uint16_t)((uint16_t)o->vx + (uint16_t)add);
}

static void add_vy(Object *o, uint16_t add)
{
    o->vy = (int16_t)(uint16_t)((uint16_t)o->vy + add);
}

/* @routine 072B:3A4 FlashByHeight: the head's flash shows on it; while the head comes on, an attribute by its height; else none. */
static void attr_by_head(unsigned slot)
{
    const Object *head = &g.objects[HEAD];
    Object *o = &g.objects[slot];

    if (head->sprite_attr == FLASH_ATTR)
        o->sprite_attr = FLASH_ATTR;
    else if (head->state == 2)
        o->sprite_attr = stage3s_chain_attr_by_height(object_px_y_in_screen(o) >> 4);
    else
        o->sprite_attr = 0;
}

/* @routine 072B:3DB FaceByVelocityAndCatch: it faces by its X speed's sign; in the band Y $74 to $AF of the first screen, moving the
   way the head's layer mask names, it is drawn behind the background. */
static void face_and_layer(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t moving = o->vy < 0 ? 2u : 1u;
    uint16_t y = object_px_y(o);

    o->facing_left = o->vx < 0 ? 0u : 1u;
    o->sprite_flip = 0;
    if ((moving & head_own(HEAD)->layer_mask) == 0 || y >= 0x100)    /* only on the first screen */
        return;
    if (y >= 0x74 && y < 0xB0)
        o->sprite_flip = BEHIND;
}

/* @routine 072B:42E StartPieceChain: its speed and flip cleared, the speed history emptied, and the 22 segments started at its place
   in the slots after it, numbered 0 to 21. */
static void start_chain(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->vx = 0;
    o->vy = 0;
    o->sprite_flip = 0;
    memset(g.chain_vx_history, 0, sizeof g.chain_vx_history);
    memset(g.chain_vy_history, 0, sizeof g.chain_vy_history);
    for (unsigned n = 0; n < SEGMENTS; n++) {
        unsigned to = slot + 1u + n;

        object_clear(to);
        object_start_at_place(KIND_SEGMENT, slot, to);
        OBJECT_OWN(Stage3sChainPart, &g.objects[to])->index = (uint8_t)n;
    }
}

/* @routine 072C:1BE HitboxByVerticalDirection */
static void hitbox_by_sign(Object *o)
{
    o->hitbox_on = stage3s_chain_hitbox_by_sign(o->vy < 0 ? 1u : 0u);
}

/* Near the bottom of the first screen (Y $E0 to $EF): sound $23 and a burst of debris.
   @routine 072C:656 BurstAtHeightE0 */
static void edge_debris(unsigned slot)
{
    uint16_t y = object_px_y(&g.objects[slot]);

    if (y < 0xE0 || y >= 0xF0)
        return;
    sound_play(EDGE_SOUND);
    start_debris_burst(slot, 0);
}

/* ---- the head: kind $24 ---- */

/* @routine 072B:76E StepThenMusicAgain (state 1): it rises through its list; at step 2 the music fades and the CD is kept playing; at
   its end it becomes hittable, the stage's music plays again, it leaves its scroll band, the boss gauge comes on and it runs at its
   own pace while time is slowed. */
static void rise(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, stage3s_chain_list(CHAIN_LIST_RISE));

    if (step == FRAME_LIST_ENDED) {
        o->hitbox_on = HIT_ON;
        g.stage_flags &= (uint8_t)~0x18u;
        music_track_again();
        o->scroll_band = 0;
        g.stage_flags |= 0x04u;
        o->pace |= 0x50u;
        o->state++;
        return;
    }
    if (step == FRAME_CHANGED && o->anim_step == 2) {
        g.stage_flags |= 0x10u;
        sound_fade_music();
    }
}

/* @routine 072C:0E9 ShiftObjectsX: every other frame the head and its segments move a pixel towards the side it came on from.
   The original adds the table's signed 16-bit step to each slot's pixel word (X low and screen byte) and leaves the fraction alone
   (ref enemies_stage06_temp.c:1010-1017), as the part-setter does. */
static void shift_chain(unsigned slot)
{
    Stage3sChainHead *h = head_own(slot);
    int16_t shift = stage3s_chain_shift(h->side);

    if ((h->frames & 0x01u) != 0)
        return;
    for (unsigned t = HEAD; t < CHAIN_END; t++)
        object_set_px_x(&g.objects[t], (uint16_t)(object_px_x(&g.objects[t]) + (uint16_t)shift));
}

/* @routine 072C:1CF LiftObjectsBySlowFraction (ref enemies_stage06_temp.c:964-972, per slot `other` from $10 to $26:
       frac = y_frac[slot]; sum = frac + $E0; y_frac[slot] = sum;
       y_lo[other] += carry of that add; y_hi[other] += carry of the y_lo add)
   In whole values: the head's Y fraction (its low byte) takes $E0 once for each of the 23 slots, and slot `other` (the head's own
   pixel the first time) takes as a pixel down the number of 256s that the running total passed in its own step. With f the fraction on
   entry and n the step (1 for slot $10, 23 for slot $26): slot n gets (f + n * $E0) / 256 - (f + (n - 1) * $E0) / 256, and the head's
   fraction ends at (f + 23 * $E0) mod 256. The pixel is the whole 16-bit word of the slot (y_lo and y_hi). */
#define LIFT_STEP 0xE0u

static void lift_chain(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint32_t fraction = object_y_fraction(o);      /* the head's Y fraction on entry */

    for (unsigned t = HEAD; t < CHAIN_END; t++) {
        uint32_t n = t - HEAD + 1u;
        uint32_t lifted = ((fraction + n * LIFT_STEP) >> 8) - ((fraction + (n - 1u) * LIFT_STEP) >> 8);
        Object *p = &g.objects[t];

        object_set_px_y(p, (uint16_t)(object_px_y(p) + lifted));
    }
    object_set_y_fraction(o, (uint8_t)(fraction + (CHAIN_END - HEAD) * LIFT_STEP));
}

static void attack(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage3sChainHead *h = head_own(slot);
    int to;

    switch (o->substate) {
    case 0:                             /* @routine 072C:02C StopAndPickPhase */
        h->mode = 0;
        o->vx = 0;
        o->vy = 0;
        o->substate = stage3s_chain_pick(h->picks);
        h->picks++;
        break;
    case 1:                             /* @routine 072C:053 StartPieceStreamA: sound $88; on from a side at random, its chain started */
        sound_play(0x88);
        h->mode = 1;
        h->layer_mask = 2;
        o->frame = 0x10;
        h->side = next_random(&g.random) & 0x01u;
        object_set_px_x(o, stage3s_chain_orbit_x(h->side));
        object_set_px_y(o, stage3s_chain_orbit_y(h->side));
        start_chain(slot);
        h->angle = 0;
        o->substate++;
        break;
    case 2:                             /* @routine 072C:09C OrbitingObject: loops across the screen; back to picking off the far side */
        shift_chain(slot);
        object_set_velocity_from_angle(o, h->angle, 0x0400);
        add_vx(o, stage3s_chain_orbit_vx_add(h->side));
        object_apply_velocity(slot);
        h->angle = (uint8_t)(h->angle + stage3s_chain_orbit_turn(h->side));
        if ((object_px_x(o) >= 0xFE00 && object_px_x(o) < 0xFF00) || (object_px_x(o) >= 0x0200 && object_px_x(o) < 0x0300))
            o->substate = 0;      /* X screen byte $FE or $02 (ref enemies_stage06_temp.c:1089) */
        break;
    case 3: {                           /* @routine 072C:116 StartPieceStreamB: sound $89; from below at a random X, diving up */
        h->layer_mask = 2;
        sound_play(0x89);
        restart_list(o);
        object_set_px_x(o, next_random(&g.random));      /* the whole pixel: screen 0, a random low byte; the fraction stays */
        object_set_px_y(o, 0x0110);
        start_chain(slot);
        o->vx = stage3s_chain_dive_vx(next_random(&g.random) & 0x03u);
        o->vy = stage3s_chain_dive_vy(next_random(&g.random) & 0x03u);
        o->substate++;
        if (object_left_of_player(slot))
            object_negate_velocity_x(slot);
        break;
    }
    case 4:                             /* @routine 072C:180 StepFallingPieceStream: over and down out of the screen */
        (void)object_play_list(slot, stage3s_chain_list(CHAIN_LIST_DIVE));
        hitbox_by_sign(o);
        lift_chain(slot);
        add_vy(o, 0x002C);
        object_apply_velocity(slot);
        if (object_y_screen(o) == 8) {
            o->sprite_attr = 0;
            o->substate = 0;
        }
        break;
    case 5:                             /* @routine 072C:1F0 StartPieceStreamC: a leap up from below on a side */
        h->layer_mask = 3;
        h->thrown = 0;
        h->side = next_random(&g.random) & 0x01u;
        object_set_px_x(o, stage3s_chain_leap_x(h->side));      /* the whole pixel: screen 0, the table's low byte; the fraction stays */
        object_set_px_y(o, 0x0110);
        start_chain(slot);
        /* Whole: start_chain (072B:42E) has just cleared both speeds in full, fractions too, so the table's X speed and $F700 are all of them. */
        o->vx = (int16_t)stage3s_chain_leap_vx(h->side);
        o->vy = -0x0900;
        o->frame = 0x80;
        restart_list(o);
        h->mode = 2;
        h->count = 0x30;
        o->substate++;
        break;
    case 6:                             /* @routine 072C:242 AccelerateAndSway: falls back, its X speed swayed, for $30 frames */
        add_vy(o, 0x002C);
        object_apply_velocity(slot);
        add_vx(o, stage3s_chain_leap_vx_add(h->side));
        if (--h->count != 0)
            break;
        h->mode = 3;
        o->substate++;
        break;
    case 7:                             /* @routine 072C:280 StepThenCount */
        if (object_play_list(slot, stage3s_chain_list(CHAIN_LIST_LAND)) != FRAME_LIST_ENDED)
            break;
        h->count = 0x80;
        o->substate++;
        break;
    case 8: {                           /* @routine 072C:29F StepPieceEmitter: throws up to four pieces from step $10 at frame $13 */
        FrameStep step = object_play_list(slot, stage3s_chain_list(CHAIN_LIST_THROW));

        if (step == FRAME_LIST_ENDED) {
            o->substate++;
            break;
        }
        if ((h->frames & 0x03u) != 0 || o->anim_step < 0x10 || o->frame != 0x13 || h->thrown >= 4)
            break;
        to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
        if (to < 0)
            break;
        object_start_at_place(KIND_THROWN, slot, (unsigned)to);
        g.objects[to].facing_left = o->facing_left;
        OBJECT_OWN(Stage3sChainPart, &g.objects[to])->index = h->thrown;
        h->thrown++;
        break;
    }
    case 9:                             /* @routine 072C:329 StepThenStop */
        if (object_play_list(slot, stage3s_chain_list(CHAIN_LIST_SINK)) != FRAME_LIST_ENDED)
            break;
        h->mode = 4;
        o->vy = 0;
        o->substate++;
        break;
    case 10:                            /* @routine 072C:34C FallUntilLevel2 */
        object_apply_gravity(slot);
        object_apply_velocity_y(slot);
        if (object_y_screen(o) == 2)
            o->substate = 0;
        break;
    default:    /* the original's table at $B816 has the entries 0 to 10 */
        fprintf(stderr, "rondo: stage3s attack: substate %u is past the last (10)\n", (unsigned)o->substate);
        exit(1);
    }
}

/* @routine 072C:5A5 (the dissolve, as stage 2 secret's boss's): of each of its 8 patterns' 64 words, every fourth from the row the
   step's high bits name loses the bit its low bits name.
   @routine 072C:35D JumpByPhaseKeepingPoint072C35D
   @routine 072C:4E6 EachOfPatterns072C_4E6 */
static void dissolve(uint8_t step)
{
    unsigned row = step >> 4;
    uint16_t mask = (uint16_t)~(1u << (step & 0x0Fu));

    for (unsigned pattern = 0; pattern < STAGE3S_CHAIN_PATTERNS; pattern++) {
        for (unsigned n = 0; n < STAGE3S_CHAIN_PATTERN_WORDS; n++) {
            TileWord at;
            uint16_t word;

            if ((n & 3u) != row)
                continue;
            at = stage3s_chain_pattern_word(pattern, n);
            word = (uint16_t)(tile_word(at.tile, at.word) & mask);
            tile_words_put(at.tile, at.word, &word, 1);
        }
    }
}

static void dead(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage3sChainHead *h = head_own(slot);
    int to;

    g.keeps_last_point = 1;
    switch (o->substate) {
    case 0:                             /* @routine 072C:37E CalmSlots11To26_072C */
        for (unsigned t = HEAD + 1u; t < CHAIN_END; t++)
            g.objects[t].pace &= 0x87u;
        o->hitbox_on = 0;
        o->vy = 0;
        h->mode = 3;
        o->substate++;
        break;
    case 1:                             /* @routine 072C:39F FallUntilScreen4_072C, 072C:3C7 SpawnEveryFew072C_3C7 */
        h->mode = 5;
        object_apply_gravity(slot);
        object_apply_velocity_y(slot);
        if ((h->frames & 0x07u) == 0) {
            to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
            if (to >= 0)
                object_start_at_place(KIND_SPARK, slot, (unsigned)to);
        }
        if (object_y_screen(o) != 4)
            break;
        h->layer_mask = 0;
        h->mode = 6;
        h->count = 0x30;
        o->substate++;
        break;
    case 2: {                           /* @routine 072C:3D9 RaiseColumn072C: sound $8A; the chain stood up as a column under the player */
        uint16_t offset = 0x10;

        if (--h->count != 0)
            break;
        sound_play(0x8A);
        object_copy_place(0, slot);
        object_set_px_y(o, 0x0140);
        start_chain(slot);
        for (unsigned t = HEAD + 1u; t < CHAIN_END; t++, offset = (uint16_t)(offset + 0x10u))
            object_set_px_y(&g.objects[t], (uint16_t)(object_px_y(&g.objects[t]) + offset));
        o->hitbox_on = HIT_ON;
        o->vx = 0;
        o->vy = -0x0980;
        restart_list(o);
        o->substate++;
        break;
    }
    case 3:                             /* @routine 072C:43F RiseTrailingDebris072C: leaps, sound $23 and debris every 4 frames */
        if ((h->frames & 0x03u) == 0) {
            sound_play(EDGE_SOUND);
            start_debris_burst(slot, 0);
        }
        (void)object_play_list(slot, stage3s_chain_list(CHAIN_LIST_LEAP));
        add_vy(o, 0x002C);
        object_apply_velocity(slot);
        if (o->vy < 0)
            break;
        o->hitbox_on = 0;
        h->mode = 7;
        restart_list(o);
        h->count = 0x16;
        o->substate++;
        break;
    case 4:                             /* @routine 072C:495 DissolveFall072C, 072C:4B9 FallThenBecome22_072C */
        (void)object_play_list(slot, stage3s_chain_list(CHAIN_LIST_DISSOLVE));
        if ((h->frames & 0x03u) != 0)
            break;
        h->dissolve = (uint8_t)((h->dissolve + DISSOLVE_STEP) % DISSOLVE_PHASES);
        dissolve(h->dissolve);
        add_vy(o, 0x0018);
        object_apply_velocity(slot);
        if (object_y_screen(o) < 2)
            break;
        object_clear(slot);
        o->kind = KIND_PICKUP;
        break;
    default:    /* the original's table at $BB74 has the entries 0 to 4 */
        fprintf(stderr, "rondo: stage3s dead: substate %u is past the last (4)\n", (unsigned)o->substate);
        exit(1);
    }
}

/*
 * @routine 072B:348 RunDriftObject
 * @routine 072C:004 JumpByPhaseTable072C004
 * @routine 072C:6B5 FallAndGo072C
 * @routine 072C:6C4 LaunchByPattern072C
 * WHAT IT DOES: Kind $24. Counts its frames; once dead (and not yet in state 3) goes to state 3; its attribute and facing; its
 * state (its record and event, the rise, the attacks, the death); then its speed goes to the front of the history its segments
 * follow.
 */
void stage3s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];

    head_own(slot)->frames++;
    if ((o->hit_status & DEAD_FLAG) != 0 && o->state < STATE_DEAD) {   /* @routine 072B:38D RaiseStateOnFlag */
        o->state = STATE_DEAD;
        o->substate = 0;
    }
    attr_by_head(slot);
    face_and_layer(slot);
    switch (o->state) {                 /* @routine 072B:40D JumpByStateTableB */
    case 0:                             /* @routine 072B:427 StartWithEvent */
        (void)object_load_record(slot);
        (void)record_object_event(slot);
        break;
    case 1: rise(slot); break;
    case 2: attack(slot); break;
    case STATE_DEAD: dead(slot); break;
    default:    /* the original's table at $B41F has the entries 0 to 3 */
        fprintf(stderr, "rondo: stage3s_kind_24: state %u is past the last (3)\n", (unsigned)o->state);
        exit(1);
    }
    memmove(&g.chain_vx_history[1], &g.chain_vx_history[0], (HISTORY - 1u) * sizeof g.chain_vx_history[0]);
    memmove(&g.chain_vy_history[1], &g.chain_vy_history[0], (HISTORY - 1u) * sizeof g.chain_vy_history[0]);
    g.chain_vx_history[0] = o->vx;
    g.chain_vy_history[0] = o->vy;
}

/* ---- the segments: kind $25 ---- */

/* @routine 072C:58B (from $BDD0)
 * @routine 072C:5D0 FollowPathAndShow
 * @routine 072C:66E JumpToFollowPathAndShow (one JMP to it)
 * the speed the head had `lag` + 4 frames ago, moved by. */
static void follow_history(unsigned slot, uint8_t lag)
{
    Object *o = &g.objects[slot];
    unsigned at = (unsigned)lag + 4u;

    if (at >= HISTORY) {        /* the original wraps the index in a byte; the lags are at most 21 * 4 (stage3s_tables) */
        fprintf(stderr, "rondo: stage3s follow_history: lag %u + 4 is past the history's last entry (%u)\n", (unsigned)lag, HISTORY - 1u);
        exit(1);
    }
    o->vx = g.chain_vx_history[at];
    o->vy = g.chain_vy_history[at];
    object_apply_velocity(slot);
}

/* (from $BDF5) The edge's debris; its frame by its number and its hitbox by its frame; moving slower than 2 pixels across, the
   frame 7 on.
   @routine 072C:5F5 ShowByVelocity */
static void segment_frame(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t size;

    edge_debris(slot);
    o->frame = stage3s_segment_frame(OBJECT_OWN(Stage3sChainPart, o)->index);
    size = stage3s_segment_half_size((uint8_t)(o->frame - 1u));
    o->hitbox_half_w = size;
    o->hitbox_half_h = size;
    if (o->vx >= 0x0200 || o->vx < -0x0200)       /* the whole part from 2 up to $FD */
        return;
    o->frame = (uint8_t)(o->frame + 7u);
}

/*
 * @routine 072C:58B CheckedJump072C58B
 * @routine 072C:5A7 LoadRecordA06
 * @routine 072C:708 FlyPatternUnlessHeld072C
 * @routine 072C:5AB JumpByStageStep
 * @routine 072C:5CD SetHitboxThenFollowPath
 * @routine 072C:671 FollowPathB
 * @routine 072C:6AE StopVerticalSpeed
 * @routine 072C:6BF HideThenFall072C
 * WHAT IT DOES: Kind $25. Its attribute and facing; in state 0 its record; then by the head's mode: following the head's speeds
 * (with a hitbox by its direction, plainly, or closer behind), stopped, falling, still in a list, or falling off once the head is
 * gone.
 */
void stage3s_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t index = OBJECT_OWN(Stage3sChainPart, o)->index;

    attr_by_head(slot);
    face_and_layer(slot);
    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->state != 1) {        /* the original's table at $BDA3 has the states 0 and 1 */
        fprintf(stderr, "rondo: stage3s_kind_25: state %u is past the last (1)\n", (unsigned)o->state);
        exit(1);
    }
    switch (head_own(HEAD)->mode) {
    case 0:
        hitbox_by_sign(o);
        follow_history(slot, stage3s_segment_lag(index));
        segment_frame(slot);
        break;
    case 1:
        follow_history(slot, stage3s_segment_lag(index));
        segment_frame(slot);
        break;
    case 2:
        follow_history(slot, stage3s_segment_lag_short(index));
        segment_frame(slot);
        break;
    case 3:
        o->vy = 0;
        break;
    case 5:
        o->hitbox_on = 0;
        /* fall through: as mode 4 */
    case 4:
        object_apply_gravity(slot);
        object_apply_velocity_y(slot);
        edge_debris(slot);
        break;
    case 6:
        (void)object_play_list(slot, stage3s_chain_list(CHAIN_LIST_SEGMENT_STRUCK));
        o->hitbox_on = HIT_ON;
        follow_history(slot, stage3s_segment_lag(index));
        edge_debris(slot);
        break;
    case 7:
        o->hitbox_on = 0;
        if ((head_own(HEAD)->frames & 0x03u) != 0)
            break;
        (void)object_play_list(slot, stage3s_chain_list(CHAIN_LIST_SEGMENT_FALL));
        follow_history(slot, stage3s_segment_lag(index));
        edge_debris(slot);
        if (object_y_screen(o) != 0)
            object_clear(slot);
        break;
    default:    /* the original's table at $BDBD has the modes 0 to 7 */
        fprintf(stderr, "rondo: stage3s_kind_25: head mode %u is past the last (7)\n", (unsigned)head_own(HEAD)->mode);
        exit(1);
    }
}

/* ---- the pieces it throws: kind $26 ---- */

/*
 * @routine 072C:763 JumpByStateTable072C763
 * @routine 072C:77B StartDriftingPiece
 * @routine 072C:7AA DropAndBurst
 * @routine 072C:7F4 StepFallAfterFour
 * WHAT IT DOES: Kind $26. Its record, an X speed by its number and a Y speed of 4; with the head facing left its X speed reversed and
 * sound $25. It flies through its list down to Y $7F, where it breaks: sound $23, debris, a larger hitbox, a hop up; from step 4 of
 * its breaking list it is no longer hit-tested and falls.
 */
void stage3s_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->vx = stage3s_thrown_vx(OBJECT_OWN(Stage3sChainPart, o)->index);
        o->vy = 0x0400;                 /* whole: started in an emptied slot (object_find_free, object.h), the fraction is 0 */
        if (g.objects[HEAD].facing_left != 0) {
            object_negate_velocity_x(slot);
            sound_play(0x25);
        }
        break;
    case 1:
        (void)object_play_list(slot, stage3s_chain_list(CHAIN_LIST_THROWN_FLY));
        object_apply_velocity(slot);
        if (object_px_y_in_screen(o) < 0x7F)
            break;
        object_set_px_y_in_screen(o, 0x7F);
        sound_play(EDGE_SOUND);
        start_debris_burst(slot, 0);
        o->hitbox_half_w = 0x10;
        o->hitbox_half_h = 0x0C;
        o->vx = 0;
        o->vy = -0x0100;
        restart_list(o);
        o->state++;
        break;
    case 2:
        (void)object_play_list(slot, stage3s_chain_list(CHAIN_LIST_THROWN_BREAK));
        if (o->anim_step < 4)
            break;
        o->hitbox_on = 0;
        object_apply_gravity(slot);
        object_apply_velocity(slot);
        break;
    default:    /* the original's table at $BF75 has the states 0 to 2 */
        fprintf(stderr, "rondo: stage3s_kind_26: state %u is past the last (2)\n", (unsigned)o->state);
        exit(1);
    }
}
