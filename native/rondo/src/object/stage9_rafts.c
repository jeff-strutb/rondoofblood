/*
 * stage9_rafts.c: stage 9's rafts (the objects' overlay at sector 0EB9): kind $23, the raft that drifts right on the water and
 * carries the player, and kind $43, the raft that swings about its anchor and dips when first stepped on. Written from the reference
 * C (src/rondo: calls_b46.c, calls_b37.c, calls_b35.c, calls_b14.c, leaf_b3.c, leaf_b4.c, stage_loose_s_c.c).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage9_tables.h"
#include "math/math.h"
#include "object/stage9.h"
#include "player/player.h"

typedef OBJECT_OWN_VIEW {
    uint8_t ridden;                     /* place 0 (work_d): a bit a frame, newest in bit 0, of whether the player rides it */
    uint8_t bob;                        /* place 1 (work_e): bit 7 while its dip runs, its step in bits 0 to 6 (kind $43) */
    uint16_t frames;                    /* places 2 and 3 (work_f, work_g): its frames, counted on */
    uint8_t wave;                       /* place 4 (work_h): its wave's step (kind $23) */
    uint8_t unused_5_6[2];
    uint16_t swing;                     /* places 7 and 8 (work_k high, work_l low): its swing's angle and fraction (kind $43) */
    uint16_t anchor_x;                  /* places 9 and 10 (work_m high, work_n low): its X in the level, about which it swings */
} Stage9Raft;
OBJECT_OWN_FITS(Stage9Raft);

#define RAFT_DRIFT 0x0100               /* kind $23 drifts right a pixel a frame */
#define RAFT_WIDTH 0x20u                /* its block for the player (@routine 072A:235 ContactWithPlayer, this copy's $AA35) */
#define RAFT_HEIGHT 0x16u
#define PUSH_HELD 0x01u                 /* player_push bit 0: he is held already */
#define PUSH_RIDING 0x10u               /* bit 4 set, bits 1 and 2 cleared when he rides */
#define PUSH_RIDING_KEEP 0xF9u
#define SUB_STEP_RIDING 0x02            /* the sub-mode's step in which the raft notes his facing */
#define RIDER_FACING 0x01u              /* raft_rider bit 0: his facing while riding */
#define RIDER_RODE 0x02u                /* bit 1: he rode it then */
#define FALL_AFTER 0xB8u                /* from its $B8th frame (its frames' high byte 0) it sinks */
#define FALL_GRAVITY 0x48u
#define FALL_LIMIT (7 * 0x100)
#define SWING_FRAME 0x18
#define LOOP_STAYS_PUT 0x01u
#define LOOP_NOT_CLEARED_FAR_OFF 0x02u
#define SWING_START_ARGUED 0x8000u      /* kind $43 with a start argument starts its swing at angle $80 */
#define BOB_STEPS 0x10u

static Stage9Raft *raft_of(Object *o)
{
    return OBJECT_OWN(Stage9Raft, o);
}

/* The object's X in the level: the scroll's X plus its X on the screen. */
static uint16_t level_x(const Object *o)
{
    return (uint16_t)(scroll_level_x(0) + object_px_x(o));
}

/*
 * @routine 0EBC:0DE PushOnWhenHit0EBC
 * WHAT IT DOES: Unless the player is held already (player_push bit 0): with him standing on it (its block $20 by $16), his push takes
 * bit 4 and loses bits 1 and 2, and it says so; else his push is 0.
 */
bool stage9_push_on_when_hit(unsigned slot)
{
    if ((g.player_push & PUSH_HELD) != 0)
        return false;
    if (!object_contact_with_player(slot, RAFT_WIDTH, RAFT_HEIGHT)) {
        g.player_push = 0;
        return false;
    }
    g.player_push = (uint8_t)((g.player_push | PUSH_RIDING) & PUSH_RIDING_KEEP);
    return true;
}

static void note_ridden(unsigned slot)
{
    Stage9Raft *r = raft_of(&g.objects[slot]);
    bool pushed = stage9_push_on_when_hit(slot);

    r->ridden = (uint8_t)(r->ridden << 1 | (pushed ? 1u : 0u));
}

/*
 * @routine 0EBC:16F RaftFollow0EBC
 * @routine 0EBC:195 RollOnBeyond0EBB
 * @routine 0EBC:18C LoopFlagBit00EBC_18C
 * WHAT IT DOES: With the player still across, he is pushed along by its X speed (player_push bit 4) and it stays put in the scroll;
 * else it moves on in the scroll along its X speed.
 */
static void raft_follow(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[PLAYER_SLOT].vx != 0) {
        o->loop_flags &= (uint8_t)~LOOP_STAYS_PUT;
        object_apply_velocity_x(slot);
        return;
    }
    g.player_push |= PUSH_RIDING;
    g.push_x = (uint16_t)o->vx;
    o->loop_flags |= LOOP_STAYS_PUT;
}

static void ride_or_drift(unsigned slot)
{
    if ((raft_of(&g.objects[slot])->ridden & 0x01u) != 0) {
        raft_follow(slot);
        return;
    }
    object_apply_velocity_x(slot);
}

/*
 * @routine 0EBC:12C NudgeByWave0EBC
 * WHAT IT DOES: Every eighth wave tick it moves along Y by the next of its sixteen wave steps.
 */
void stage9_nudge_by_wave(unsigned slot, uint8_t *wave)
{
    Object *o = &g.objects[slot];

    if ((g.wave_counter & 0x07u) != 0)
        return;
    object_set_px_y(o, (uint16_t)(object_px_y(o) + (uint16_t)stage9_raft_wave_step(*wave)));
    (*wave)++;
}

/*
 * @routine 0EBC:0BE CallWhenLowAndDue0EBC
 * @routine 0EBB:3E4 FallUpToSpeed7_0EBB
 * WHAT IT DOES: From its $B8th frame (under 256) it sinks: $48 a frame on its Y speed until the speed reaches 7.
 */
void stage9_fall_up_to_speed_7(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->vy >= FALL_LIMIT)
        return;
    o->vy = (int16_t)((uint16_t)o->vy + FALL_GRAVITY);
}

static void sink_when_due(unsigned slot)
{
    const Stage9Raft *r = raft_of(&g.objects[slot]);

    if ((r->frames >> 8) != 0)
        return;
    if ((uint8_t)r->frames < FALL_AFTER)
        return;
    stage9_fall_up_to_speed_7(slot);
}

/*
 * @routine 0EBB:4B9 CarryPlayerY0EBB
 * WHAT IT DOES: While he rides it, the player's Y fraction and Y low move by its Y speed (his Y screen kept).
 */
void stage9_carry_player_y(unsigned slot, bool ridden)
{
    const Object *o = &g.objects[slot];
    Object *player = &g.objects[PLAYER_SLOT];

    if (!ridden)
        return;
    /* B: the add is on his place within the screen (fraction and pixel, 16 bits, carrying no further); his Y screen is run-time state and stays */
    uint16_t in_screen = (uint16_t)player->y;

    player->y = (player->y - in_screen) + (uint16_t)(in_screen + (uint16_t)o->vy);
}

/*
 * @routine 0EBC:06D RideRaft0EBC
 * @routine 0EBC:0D5 CountWord_FG_0EBC
 * WHAT IT DOES: Kind $23. It counts its frames. Its record, drifting right a pixel a frame. Then: whether the player rides it; in
 * the sub-mode's step 2 the stage notes his facing, and that he rode it; it bobs on its wave, moves in the scroll, sinks from its
 * $B8th frame, moves along Y and carries him along Y; ridden it takes him along (or moves on when he walks), else it drifts.
 * WAITS: no.
 */
void stage9_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Raft *r = raft_of(o);

    r->frames++;
    if (o->state == 0) {
        (void)object_load_record(slot);
        o->vx = RAFT_DRIFT;
        return;
    }
    note_ridden(slot);
    if (g.sub_step == SUB_STEP_RIDING) {
        g.raft_rider |= (uint8_t)(g.objects[PLAYER_SLOT].facing_left & RIDER_FACING);
        if ((r->ridden & 0x01u) != 0)
            g.raft_rider |= RIDER_RODE;
    }
    stage9_nudge_by_wave(slot, &r->wave);
    o->loop_flags &= (uint8_t)~LOOP_STAYS_PUT;
    sink_when_due(slot);
    object_apply_velocity_y(slot);
    stage9_carry_player_y(slot, (r->ridden & 0x01u) != 0);
    ride_or_drift(slot);
}

/* Its X speed back to its anchor in one frame (the speed's fraction 0), at an end of its swing. */
static void swing_back(Object *o)
{
    uint8_t away = (uint8_t)(level_x(o) - raft_of(o)->anchor_x);

    o->vx = (int16_t)(uint16_t)((uint8_t)(-away) << 8);
}

/*
 * @routine 0EBC:201 SwingingPlatform0EBC
 * WHAT IT DOES: Its X speed is its amplitude times the cosine of its swing's angle; its swing runs on by its rate. Without a start
 * argument, past a whole turn the swing is 0 again; with one, as the angle comes to $80 from below it is $80 again. At either it
 * goes back to its anchor that frame (its X fraction 0).
 */
static void swinging_platform(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Raft *r = raft_of(o);
    uint8_t before = (uint8_t)(r->swing >> 8);
    uint32_t swing;

    o->vx = (int16_t)(uint16_t)(scale_by_cosine(before, stage9_raft_swing_amplitude(o->start_arg)) >> 8);
    swing = (uint32_t)r->swing + stage9_raft_swing_rate(o->start_arg);
    r->swing = (uint16_t)swing;
    if (o->start_arg == 0) {
        if (swing <= 0xFFFFu)
            return;
        r->swing = 0;
    } else {
        if ((r->swing & 0x8000u) == 0)
            return;
        if ((before & 0x80u) != 0)
            return;
        r->swing = SWING_START_ARGUED;
    }
    o->x = (uint32_t)object_px_x(o) << 8;       /* its X fraction 0 */
    swing_back(o);
}

/*
 * @routine 0EBC:0FE BobByTable0EBC
 * WHAT IT DOES: While its dip runs, its Y low moves by the dip's next step, sixteen steps.
 */
static void bob_by_table(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Raft *r = raft_of(o);
    uint8_t step;

    if ((r->bob & 0x80u) == 0)
        return;
    step = (uint8_t)(r->bob & 0x7Fu);
    if (step == BOB_STEPS) {
        r->bob = 0;
        return;
    }
    /* B: the raft's Y screen and fraction are run-time state (it sank and rose with the wave); the dip moves its place within the screen. */
    object_add_px_y_in_screen(o, stage9_raft_bob_step(step));
    r->bob++;
}

/*
 * @routine 0EBC:19A SwingRaft0EBC
 * @routine 0EBC:0D5 CountWord_FG_0EBC
 * WHAT IT DOES: Kind $43. It counts its frames. Its record, frame $18, not cleared far off, its anchor its X in the level, and with a
 * start argument its swing at angle $80. Then: whether the player rides it; it swings; stepped on this frame and not last it dips;
 * it moves in the scroll; ridden it takes him along (or moves on when he walks), else it moves along its X speed.
 * WAITS: no.
 */
void stage9_kind_43(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Raft *r = raft_of(o);

    r->frames++;
    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = SWING_FRAME;
        o->loop_flags |= LOOP_NOT_CLEARED_FAR_OFF;
        r->anchor_x = level_x(o);
        if (o->start_arg != 0)
            r->swing = SWING_START_ARGUED;
        return;
    }
    note_ridden(slot);
    swinging_platform(slot);
    if ((r->ridden & 0x03u) == 0x01u && (r->bob & 0x80u) == 0)
        r->bob = 0x80;
    bob_by_table(slot);
    o->loop_flags &= (uint8_t)~LOOP_STAYS_PUT;
    ride_or_drift(slot);
}
