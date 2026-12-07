/*
 * stage7s_boss.c: stage 7's secret route's boss, kind $24 in slot $10 (the record's StepWithGuardTable, sectors 0CAB and 0CAC),
 * written from the overlay's bytes on the disc ($B18E to $BA81). It rises bobbing, then drifts about the screen between attacks:
 * summoning a guard (kind $28 in slot $12) that sends eyes (kind $26), vanishing and reappearing in sparks (kind $29), rising and
 * dropping bouncers (kind $27), turning, and sending hunters (kind $2A); struck, it recoils. Dead it floats to the middle, sends eight
 * orbiters (kind $2C), glows, rises and falls burning, and becomes the stage's pickup (kind $2E).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage7s_tables.h"
#include "math/math.h"
#include "object/stage7s.h"
#include "system/channels.h"

#define GUARD_SLOT 0x12u
#define KIND_GUARD 0x28
#define FREE_FIRST_SLOT 0x20u
#define FREE_END_SLOT 0x40u
#define STATE_DRIFT 3
#define STATE_ATTACK 4
#define STATE_DEAD 7

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t angle;
    uint16_t speed;                     /* 8.8 */
    uint8_t frames;                     /* counts every frame */
    uint8_t drifts;                     /* drifts made: picks the next's speed and slowing */
    uint8_t drift_wait;                 /* frames before its next attack */
    uint8_t attacks;                    /* attacks made: picks the next */
    uint8_t bouncers;                   /* bouncers sent: picks the next's angle */
} Stage7sBoss;
OBJECT_OWN_FITS(Stage7sBoss);

static Stage7sBoss *own(unsigned slot)
{
    return OBJECT_OWN(Stage7sBoss, &g.objects[slot]);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static FrameStep step_list(unsigned slot, Stage7sBossList list)
{
    return object_play_list(slot, stage7s_boss_list(list));
}

/*
 * @routine 0CAB:5A0 ResetToStateThree
 */
static void back_to_drift(Object *o)
{
    o->frame = 1;
    o->state = STATE_DRIFT;
    o->substate = 0;
}

static uint8_t angle_to(unsigned slot, uint16_t x, uint16_t y)
{
    const Object *o = &g.objects[slot];

    return angle_between(object_px_x(o), object_px_y(o), x, y);
}

static uint8_t angle_to_player(unsigned slot)
{
    const Object *player = &g.objects[0];

    return angle_to(slot, object_px_x(player), object_px_y(player));
}

static void start_with_facing(uint8_t kind, unsigned slot, unsigned to)
{
    object_start_at_place(kind, slot, to);
    g.objects[to].facing_left = g.objects[slot].facing_left;
}

/* ---- its drift (state 3) ---- */

/* @routine 0CAB:4AC: off the first screen, or outside X $20 to $DF or Y $20 to $BF. */
static bool out_of_band(const Object *o)
{
    if ((object_x_screen(o) | object_y_screen(o)) != 0)
        return true;
    if (object_px_x_in_screen(o) < 0x20 || object_px_x_in_screen(o) >= 0xE0)
        return true;
    return object_px_y_in_screen(o) < 0x20 || object_px_y_in_screen(o) >= 0xC0;
}

/* @routine 0CAB:40A: towards the player (or, three times in four, a random way) at a speed its drift count gives, slowing to a stop;
   a pause; again. Out of its band it starts over.
   @routine 0CAB:422 AimAtPlayerThenArm
   @routine 0CAB:457 MoveAlongAndSlow
   @routine 0CAB:4CE CountThenStop */
static void drift(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sBoss *b = own(slot);

    switch (o->substate) {
    case 0:
        b->angle = angle_to_player(slot);
        if ((b->drifts & 0x03u) != 0)
            b->angle = next_random(&g.random);
        b->speed = stage7s_boss_drift_speed(b->drifts & 0x03u);
        b->drifts++;
        o->substate++;
        break;
    case 1: {
        uint8_t slow;
        bool stopped;

        object_set_velocity_from_angle(o, b->angle, b->speed);
        object_apply_velocity(slot);
        if (out_of_band(o)) {
            b->drifts = 0;
            o->substate = 0;
            break;
        }
        slow = stage7s_boss_drift_slow(b->drifts & 0x07u);
        stopped = b->speed < slow;
        b->speed = (uint16_t)(b->speed - slow);
        if (!stopped)
            break;
        b->wait = stage7s_boss_drift_pause(next_random(&g.random) & 0x03u);
        o->substate++;
        break;
    }
    case 2:
        if (--b->wait == 0)
            o->substate = 0;
        break;
    default:                            /* the table at $B41C has 3 entries */
        stage7s_past_the_table("stage7s_boss_drift", o->substate, 3);
        break;
    }
}

/* ---- its attacks (state 4) ---- */

/* @routine 0CAB:5AE: three eyes (kind $26) in slots $13 to $15, numbered 0 to 2. */
static void send_eyes(unsigned slot)
{
    for (unsigned to = 0x13u, n = 0; to < 0x16u; to++, n++) {
        object_clear(to);
        start_with_facing(0x26, slot, to);
        OBJECT_OWN(Stage7sNumbered, &g.objects[to])->number = (uint8_t)n;
    }
}

/* @routine 0CAB:6C4 ShootEveryFourth (run by 0CAB:6AB SinkAndShootThenRestart, state 3's substate 8 below): every fourth frame, while
   above Y $A0, sound $26 and a bouncer (kind $27) from slot $20 with the next of eight angles. */
static void send_bouncer(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sBoss *b = own(slot);
    int to;

    if ((b->frames & 0x03u) != 0 || object_px_y_in_screen(o) >= 0xA0)
        return;
    to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
    if (to < 0)
        return;
    sound_play(0x26);
    start_with_facing(0x27, slot, (unsigned)to);
    g.objects[to].start_arg = b->bouncers & 0x07u;
    b->bouncers++;
}

/* @routine 0CAB:69A: rises 3 a frame while below Y $30. */
static void rise(Object *o)
{
    if (object_px_y_in_screen(o) >= 0x30)
        object_set_px_y(o, (uint16_t)(object_px_y(o) - 3u));   /* the low byte is $30 or more: no borrow reaches the screen */
}

/* @routine 0CAB:62B: two sparks (kind $29) from slot $20. */
static void sparks(unsigned slot)
{
    for (unsigned n = 0; n < 2; n++) {
        int to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);

        if (to >= 0)
            object_start_at_place(0x29, slot, (unsigned)to);
    }
}

/* @routine 0CAB:738: every 16 frames a hunter (kind $2A) in the first empty slot of $30 to $35. */
static void send_hunter(unsigned slot)
{
    if ((own(slot)->frames & 0x0Fu) != 0)
        return;
    for (unsigned t = 0x30u; t < 0x36u; t++) {
        if (g.objects[t].kind != 0)
            continue;
        object_clear(t);
        object_start_at_place(0x2A, slot, t);
        return;
    }
}

/* Its guard (kind $28) in slot $12, numbered as given. */
static void summon_guard(unsigned slot, uint8_t n)
{
    object_clear(GUARD_SLOT);
    object_start_at_place(KIND_GUARD, slot, GUARD_SLOT);
    OBJECT_OWN(Stage7sNumbered, &g.objects[GUARD_SLOT])->number = n;
    g.objects[GUARD_SLOT].facing_left = g.objects[slot].facing_left;
}

/*
 * @routine 0CAB:759 SoundRestartSubstate0CAB_759
 * @routine 0CAB:768 ListByFacingThenState3_0CAB
 * @routine 0CAB:509 PickNextMoveBySide
 * @routine 0CAB:55C StepThenSpawnShot
 * @routine 0CAB:591 StartShotsUnlessThere
 * @routine 0CAB:5CD StepThenWaitLonger
 * @routine 0CAB:5F1 FlickerAndStartPieces
 * @routine 0CAB:640 StepThenRest
 * @routine 0CAB:666 StepThenThrowShot
 * @routine 0CAB:687 SinkWhenPartnerGone
 * @routine 0CAB:6F3 StepThenThrowSlowShot
 * @routine 0CAB:719 SetLongWait
 * @routine 0CAB:722 SinkThenRestart
 * @routine 0CAB:4D7 JumpByPhaseTable0CAB4D7
 */
static void attack(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sBoss *b = own(slot);

    switch (o->substate) {
    case 0x00: {                        /* @routine 0CAB:709: faces the player; the next attack by its health and its count */
        uint8_t row = (uint8_t)((o->health >> 1) & 0xF0u);

        o->facing_left = object_left_of_player(slot);
        o->substate = stage7s_boss_attack((uint8_t)(row + (b->attacks & 0x0Fu)));
        b->attacks++;
        break;
    }
    case 0x01:                          /* @routine 0CAB:75C: a guard numbered 1 */
        if (step_list(slot, S7B_LIST_SUMMON) != FRAME_LIST_ENDED)
            break;
        summon_guard(slot, 1);
        o->substate++;
        break;
    case 0x02:                          /* @routine 0CAB:791: once the guard is gone, the eyes, sound $2E */
        if (g.objects[GUARD_SLOT].kind == KIND_GUARD)
            break;
        send_eyes(slot);
        sound_play(0x2E);
        back_to_drift(o);
        break;
    case 0x03:                          /* @routine 0CAB:7CD: vanishes */
        if (step_list(slot, S7B_LIST_VANISH) != FRAME_LIST_ENDED)
            break;
        o->frame = 0;
        b->wait = 0x30;
        o->substate++;
        break;
    case 0x04:                          /* @routine 0CAB:7F1: sparks while away; at $18 left, a random place */
        if (--b->wait == 0) {
            o->substate++;
            break;
        }
        sparks(slot);
        if (b->wait != 0x18)
            break;
        object_set_px_x(o, stage7s_boss_appear_place(next_random(&g.random) & 0x07u));   /* screen 0 and the low byte: the whole pixel */
        object_set_px_y(o, stage7s_boss_appear_place(next_random(&g.random) & 0x07u));
        break;
    case 0x05:                          /* @routine 0CAB:840: reappears */
        if (step_list(slot, S7B_LIST_APPEAR) != FRAME_LIST_ENDED)
            break;
        back_to_drift(o);
        break;
    case 0x06:                          /* @routine 0CAB:866: a guard numbered 0 */
        if (step_list(slot, S7B_LIST_SUMMON) != FRAME_LIST_ENDED)
            break;
        object_clear(GUARD_SLOT);
        start_with_facing(KIND_GUARD, slot, GUARD_SLOT);
        o->substate++;
        break;
    case 0x07:                          /* @routine 0CAB:887: once the guard is gone, it rises */
        if (g.objects[GUARD_SLOT].kind == KIND_GUARD)
            break;
        rise(o);
        b->wait = 0x30;
        o->substate++;
        break;
    case 0x08:                          /* @routine 0CAB:8AB: bouncers while it rises */
        send_bouncer(slot);
        rise(o);
        if (--b->wait != 0)
            break;
        back_to_drift(o);
        break;
    case 0x09:                          /* @routine 0CAB:955 */
        o->substate++;
        break;
    case 0x0A:                          /* @routine 0CAB:959: sound $11 */
        sound_play(0x11);
        restart_list(o);
        o->substate++;
        break;
    case 0x0B:                          /* @routine 0CAB:968: turns; damage row 2 */
        if (step_list(slot, o->facing_left ? S7B_LIST_TURN_LEFT : S7B_LIST_TURN_RIGHT) != FRAME_LIST_ENDED)
            break;
        o->damage_row = 2;
        back_to_drift(o);
        break;
    case 0x0C:                          /* @routine 0CAB:8F3: a guard numbered 2 */
        if (step_list(slot, S7B_LIST_SUMMON) != FRAME_LIST_ENDED)
            break;
        summon_guard(slot, 2);
        o->substate++;
        break;
    case 0x0D:                          /* @routine 0CAB:919 */
        b->wait = 0x40;
        o->substate++;
        break;
    case 0x0E:                          /* @routine 0CAB:922: hunters */
        send_hunter(slot);
        if (--b->wait != 0)
            break;
        back_to_drift(o);
        break;
    case 0x0F:                          /* (the table names $B5A0, inside the eyes' step: back to its drift) */
        back_to_drift(o);
        break;
    default:                            /* the table at $B4E9 has 16 entries */
        stage7s_past_the_table("stage7s_boss_attack", o->substate, 16);
        break;
    }
}

/* ---- dead (state 7) ---- */

/* @routine 0CAC:109: at each of eight angles of its turn, the sound the angle's index gives and an orbiter (kind $2C) numbered so in
   slot $18 plus the index. */
static void send_orbiter(unsigned slot)
{
    uint8_t angle = own(slot)->angle;

    for (unsigned n = 0; n < 8; n++) {
        unsigned to;

        if (angle != stage7s_boss_orbit_angle(n))
            continue;
        sound_play(stage7s_boss_orbit_sound(n));
        to = 0x18u + n;
        object_clear(to);
        object_start_at_place(0x2C, slot, to);
        OBJECT_OWN(Stage7sOrbiter, &g.objects[to])->number = (uint8_t)n;
        return;
    }
}

/*
 * @routine 0CAC:145 ListAndSink0CAC
 * @routine 0CAC:15E ListThenWhenSlot24Gone0CAC
 * @routine 0CAC:032 JumpByPhaseKeepingPoint0CAC032
 * @routine 0CAC:059 ListThenStep0CAC_059
 * @routine 0CAC:178 ListThenStep0CAC_178
 * @routine 0CAC:21E SpawnWithSound0CAC
 * @routine 0CAC:19C AimUpUntilTop0CAC
 * @routine 0CAC:0CE CircleCentre0CAC
 * @routine 0CAC:1E1 FallThenBecome2E_0CAC
 * @routine 0CAC:0B4 InWindow0CAC
 * @routine 0CAC:075 AimUntilInWindow0CAC
 */
static void dead(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sBoss *b = own(slot);
    const Object *player = &g.objects[0];

    g.keeps_last_point = 1;
    switch (o->substate) {
    case 0:
        if (step_list(slot, S7B_LIST_DEATH) == FRAME_LIST_ENDED)
            o->substate++;
        break;
    case 1:                             /* floats to X $80, Y $20 */
        (void)step_list(slot, S7B_LIST_DEATH_FLOAT);
        object_set_velocity_from_angle(o, angle_to(slot, 0x0080, 0x0020), 0x0100);
        object_apply_velocity(slot);
        if (object_px_x_in_screen(o) >= 0x7F && object_px_x_in_screen(o) < 0x82 && object_px_y_in_screen(o) >= 0x1F && object_px_y_in_screen(o) < 0x22) {
            b->angle = 0xC0;
            o->substate++;
        }
        break;
    case 2:                             /* circles X $80, Y $70 at $50, sending the orbiters */
        (void)step_list(slot, S7B_LIST_DEATH_FLOAT);
        object_set_px_x(o, 0x0080);
        object_set_px_y(o, 0x0070);
        object_set_velocity_from_angle(o, b->angle, 0x5000);
        object_apply_velocity(slot);
        b->angle++;
        send_orbiter(slot);
        if (b->angle == 0xC0)
            o->substate++;
        break;
    case 3:                             /* sinks to Y $70 */
        (void)step_list(slot, S7B_LIST_DEATH_FLOAT);
        /* the circle of substate 2 leaves its Y within $20 to $C0 of the first screen ($70 less or plus $50), and this stops at $70:
           the pixel never wraps, so the original's low-byte add is the whole position one pixel down */
        o->y = (o->y + 0x100u) & OBJ_POS_MASK;
        if (object_px_y_in_screen(o) >= 0x70)
            o->substate++;
        break;
    case 4:                             /* until the first orbiter is gone */
        (void)step_list(slot, S7B_LIST_DEATH_FLOAT);
        if (g.objects[0x18].kind != 0)
            break;
        restart_list(o);
        o->substate++;
        break;
    case 5:
        if (step_list(slot, S7B_LIST_DEATH_GLOW) == FRAME_LIST_ENDED)
            o->substate++;
        break;
    case 6:                             /* flies at a point 32 down on the player's X; above Y $28, sound $BE */
        object_set_velocity_from_angle(o, angle_to(slot, object_px_x(player), 0x0020), 0x0300);
        object_apply_velocity(slot);
        if (object_px_y_in_screen(o) >= 0x28)
            break;
        sound_play(0xBE);
        restart_list(o);
        o->vx = 0;
        o->vy = 0;
        o->substate++;
        break;
    case 7: {                           /* falls burning (sound $18, kind $2D from slot $20); far below, the pickup */
        int to;

        (void)step_list(slot, S7B_LIST_DEATH_FALL);
        to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
        if (to >= 0) {
            sound_play(0x18);
            object_start_at_place(0x2D, slot, (unsigned)to);
        }
        object_apply_gravity(slot);
        object_apply_velocity_y(slot);
        if (object_y_screen(o) < 5)
            break;
        object_clear(slot);
        o->kind = 0x2E;
        o->state = 0;
        object_clear(0x11);
        break;
    }
    default:                            /* the table at $B849 has 8 entries */
        stage7s_past_the_table("stage7s_boss_dead", o->substate, 8);
        break;
    }
}

/*
 * @routine 0CAB:3B9 TurnAngleBack
 * @routine 0CAB:2E2 JumpByStateTableD
 * @routine 0CAB:389 SlideAngleDown
 * @routine 0CAB:3A0 SlideAngleUp
 */
static void run_state(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sBoss *b = own(slot);
    bool stopped;

    switch (o->state) {
    case 0:                             /* @routine 0CAB:304: its record; the eye (kind $25) in slot $11 */
        (void)object_load_record(slot);
        object_clear(0x11);
        object_start_at_place(0x25, slot, 0x11);
        b->wait = 0x80;
        break;
    case 1:                             /* @routine 0CAB:31C: the stage's music again, sound $BF */
        if (--b->wait != 0)
            break;
        g.stage_flags &= (uint8_t)~0x18u;
        music_track_again();
        sound_play(0xBF);
        b->speed = 0x8000;
        o->state++;
        break;
    case 2:                             /* @routine 0CAB:339: rises at Y $70, bobbing as its speed falls, grows and falls again */
        (void)step_list(slot, S7B_LIST_RISE);
        object_set_px_y(o, 0x70);       /* screen 0 and the low byte $70 */
        o->vy = scale_by_cosine(b->angle, b->speed);
        object_apply_velocity_y(slot);
        b->angle ^= 0x80u;
        switch (o->substate) {
        case 0:
            b->speed = (uint16_t)(b->speed - 0x0100u);
            if (b->speed < 0x0100u)
                o->substate++;
            break;
        case 1:
            b->speed = (uint16_t)(b->speed + 0x00C0u);
            if (b->speed >= 0x1000u)
                o->substate++;
            break;
        case 2:
            stopped = b->speed < 0x0080u;
            b->speed = (uint16_t)(b->speed - 0x0080u);
            if (!stopped)
                break;
            g.stage_flags |= 0x04u;
            o->frame = 1;
            o->hitbox_on = 2;
            o->state++;
            break;
        default:                            /* the table at $B383 has 3 entries */
            stage7s_past_the_table("stage7s_boss_slide", o->substate, 3);
            break;
        }
        break;
    case STATE_DRIFT:                   /* @routine 0CAB:3E5: drifts until its wait runs out, then attacks */
        drift(slot);
        if (b->drift_wait != 0) {
            b->drift_wait--;
            break;
        }
        b->drift_wait = stage7s_boss_drift_wait(next_random(&g.random) & 0x03u);
        o->state = STATE_ATTACK;
        o->substate = 0;
        break;
    case STATE_ATTACK:
        attack(slot);
        break;
    case 5:                             /* @routine 0CAB:7A9: (the player down) */
        if (step_list(slot, S7B_LIST_PLAYER_DOWN) != FRAME_LIST_ENDED)
            break;
        back_to_drift(o);
        break;
    case 6:                             /* @routine 0CAB:7CD: struck, it recoils from the player (sound $C0) */
        if (o->substate == 0) {
            sound_play(0xC0);
            b->drift_wait >>= 2;
            object_set_velocity_from_angle(o, (uint8_t)(angle_to_player(slot) + 0x80u), 0x0080);
            o->substate++;
            break;
        }
        if (o->hit_taken >= 5) {
            o->damage_row = 3;
            o->state = STATE_ATTACK;
            o->substate = 9;
            break;
        }
        object_apply_velocity(slot);
        if (step_list(slot, S7B_LIST_RECOIL) != FRAME_LIST_ENDED)
            break;
        back_to_drift(o);
        break;
    case STATE_DEAD:
        dead(slot);
        break;
    default:                            /* the table at $B2F4 has 8 entries */
        stage7s_past_the_table("stage7s_kind_24", o->state, 8);
        break;
    }
}

/*
 * @routine 0CAB:18E StepWithGuardTable
 * WHAT IT DOES: Kind $24. Counts its frames; struck by a hit of 5 or more while drifting it recoils (state 6); dead (before state 7) it
 * goes to state 7 facing right; while the player is down (state 9) and it drifts, state 5; its hitbox by its frame; its state; then its
 * frame starts list channel 5's list $81 plus the frame's.
 */
void stage7s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sHitbox box;
    uint8_t list;

    own(slot)->frames++;
    if (o->state == STATE_DRIFT && o->hit_taken >= 5) {                         /* @routine 0CAB:203 */
        restart_list(o);
        o->state = 6;
        o->substate = 0;
    }
    if ((o->hit_status & 0x80u) != 0 && o->state < STATE_DEAD) {              /* @routine 0CAB:220 */
        o->facing_left = 0;
        restart_list(o);
        o->state = STATE_DEAD;
        o->substate = 0;
    }
    if (g.objects[0].state == 9 && o->state == STATE_DRIFT) {                   /* @routine 0CAB:240 */
        o->facing_left = 0;
        restart_list(o);
        o->state = 5;
        o->substate = 0;
    }
    if (o->frame != 0 && stage7s_boss_hitbox((uint8_t)(o->frame - 1u), &box)) { /* @routine 0CAB:260 */
        o->hitbox_dx = box.dx;
        o->hitbox_dy = box.dy;
        o->hitbox_half_w = box.half_w;
        o->hitbox_half_h = box.half_h;
    } else {
        o->hitbox_half_w = 0;
        o->hitbox_half_h = 0;
    }
    run_state(slot);
    list = stage7s_boss_frame_list(o->frame);
    if (list != 0)
        list_channel_start(5, LIST_KIND_ONCE, (uint8_t)(list + 0x81u));
}
