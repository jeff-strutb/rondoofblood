/*
 * stage5s_kinds.c: stage 5's secret route's smaller kinds (the record's sectors 09EA to 09EC), written from the overlay's bytes on
 * the disc. Slot $10 holds the boss (kind $21), which kind $23 in slot $10 becomes.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage5s_tables.h"
#include "math/math.h"
#include "object/stage5s.h"
#include "player/player.h"
#include "system/channels.h"
#include "object/stage5_stop.h"
#include "system/progress.h"

#define BOSS 0x10u
#define KIND_BOSS 0x21

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static void add_vy(Object *o, int16_t add)
{
    o->vy = (int16_t)(uint16_t)((uint16_t)o->vy + (uint16_t)add);
}

/* Off the first screen down (its Y's high byte not 0), cleared. */
static void clear_off_screen(unsigned slot)
{
    if (object_y_screen(&g.objects[slot]) != 0)
        object_clear(slot);
}

/* Above Y -$80, as the original tests it (RiseUntilAboveGround, enemies_stage09_temp.c:1219-1229): the Y screen byte negative (bit 7 set,
   $80 and over) and the pixel byte under $80 (bit 7 clear). */
static bool above_minus_80(const Object *o)
{
    return object_y_screen(o) >= 0x80u && object_px_y_in_screen(o) < 0x80u;
}

/* An 8.8 angle's whole part (the angle itself) and setting it with the fraction kept. */
static uint8_t angle_whole(uint16_t angle)
{
    return (uint8_t)(angle >> 8);
}

static uint16_t angle_with_whole(uint16_t angle, uint8_t whole)
{
    return (uint16_t)step_with_whole((int16_t)angle, (int8_t)whole);
}

/* ---- kind $22: what stands with the boss ---- */

/* @routine 09EA:6CD StartOnPlayerAnimation: kind $22. Its record with a hitbox offset of $15, $14; then at the boss's place with its
   facing, playing the list the boss's state picks.
   @routine 09EB:6CD StartOnPlayerAnimation */
void stage5s_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->hitbox_dx = 0x15;
        o->hitbox_dy = 0x14;
        return;
    }
    object_copy_place(BOSS, slot);
    o->facing_left = g.objects[BOSS].facing_left;
    (void)object_play_list(slot, stage5s_list(stage5s_standing_list(g.objects[BOSS].state)));
}

/* ---- kind $23: the wakers (the one in slot $10 becomes the boss) ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t speed;                      /* its swing: speed (whole pixels), angle, the speed's fall, the angle's step */
    uint8_t angle;
    uint8_t slow;
    uint8_t turn;
} Stage5sWaker;
OBJECT_OWN_FITS(Stage5sWaker);

/*
 * @routine 09EB:578 LaunchOnTimer
 * @routine 09EB:5ED AdvanceOnTimer
 * @routine 09EB:539 JumpByStateTableE
 * @routine 09EB:55F WaitForPage2
 * @routine 09EB:5BB RiseUntilAboveGround
 * @routine 09EB:5DD WaitForSlot10State4
 * @routine 09EB:654 FinalSpinAndEnd
 */
static void waker_state(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5sWaker *w = OBJECT_OWN(Stage5sWaker, o);
    Stage5sSwing swing;

    switch (o->state) {
    case 0:                             /* @routine 09EA:559 */
        (void)object_load_record(slot);
        (void)record_object_event(slot);
        break;
    case 1:                             /* @routine 09EA:55F: once the scroll reaches screen 2 (sound $A2 for the one in slot $10) */
        if (g.x_hi_screen[0] != 2)
            break;
        w->wait = 0x40;
        o->state++;
        if (slot == BOSS)
            sound_play(0xA2);
        break;
    case 2:                             /* @routine 09EA:578: after its wait, a burst its start argument gives */
        if (--w->wait != 0)
            break;
        o->frame = (uint8_t)(o->start_arg + 0x12u);
        o->vx = stage5s_waker_vx(o->start_arg);     /* the stream emptied the slot and state 2 runs once, before any move: the fractions are 0 */
        o->vy = stage5s_waker_vy(o->start_arg);
        o->state++;
        break;
    case 3:                             /* @routine 09EA:5BB: rising, its Y speed falling $40 a frame, until above Y -$80 */
        object_apply_velocity(slot);
        add_vy(o, -0x0040);
        if (above_minus_80(o))
            o->state++;
        break;
    case 4:                             /* @routine 09EA:5DD: waits for the boss's state 4 */
        if (g.objects[BOSS].state < 4)
            break;
        w->wait = 0x40;
        o->state++;
        break;
    case 5:                             /* @routine 09EA:5ED: its swing */
        if (--w->wait != 0)
            break;
        swing = stage5s_waker_swing(o->start_arg);
        w->speed = swing.speed;
        w->angle = swing.angle;
        w->slow = swing.slow;
        w->turn = swing.turn;
        o->state++;
        break;
    case 6:                             /* @routine 09EA:654: swings in from X $B0, Y $98; slowed to nothing, slot $10's becomes the boss */
        object_set_px_x(o, 0xB0);            /* screen 0, pixel $B0: its fraction stays (the swing's velocity left one) */
        object_set_px_y(o, 0x98);
        object_set_velocity_from_angle(o, w->angle, (uint16_t)(w->speed << 8));
        object_apply_velocity(slot);
        w->angle = (uint8_t)(w->angle + w->turn);
        if (w->speed >= w->slow) {
            w->speed = (uint8_t)(w->speed - w->slow);
            break;
        }
        w->speed = 0;
        if (slot != BOSS)
            break;
        g.stage_flags &= (uint8_t)~0x18u;
        music_track_again();
        (void)script_slot_start_sole(3, 0);
        sound_play(0xA1);
        o->kind = KIND_BOSS;
        o->state = 0;
        g.level_y_word = 0;
        g.scroll_x_max = 0x027E;
        o->frame = 1;
        for (unsigned t = BOSS + 1u; t < 0x20u; t++)
            object_clear(t);
        break;
    default:
        stage5_stop("JumpByStateTableE", "state", (unsigned)(o->state), 7u);
        break;
    }
}

/*
 * @routine 09EA:4FF PickWaterOnTenth
 * @routine 09EB:4FF PickWaterOnTenth
 * @routine 09EB:51E PickWaterLevel
 * WHAT IT DOES: Kind $23, by its state (its record and event, the wait for screen 2, a burst, its rise, the wait for the boss, a
 * swing to the boss's place). The one in slot $10, from state 2: the level's Y shakes with the wave counter, the player holds his
 * starting pose and his pad is held empty for 3 frames.
 */
void stage5s_kind_23(unsigned slot)
{
    waker_state(slot);
    if (slot != BOSS || g.objects[slot].state < 2)
        return;
    g.level_y_word = stage5s_shake(g.wave_counter & 0x03u);     /* @routine 09EA:51E */
    g.start_pose = 2;
    player_force_pad(3, 0);
}

/* @routine 09EA:725 StartFallingSpark09: kind $24. Its record with a hitbox offset of -$20, -8, the X speed of its facing and a Y
   speed of 3; then its list (cleared at its end), moving, its Y speed falling $18 a frame; from frame $10 no longer hit-tested.
   @routine 09EB:725 StartFallingSpark09
   @routine 09EB:752 StepFallingSpark */
void stage5s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->hitbox_dx = -0x20;
        o->hitbox_dy = -0x08;
        o->vx = stage5s_spark_vx(o->facing_left);
        o->vy = 0x0300;                 /* a fresh slot (find_free) and nothing wrote its Y speed before: the fraction is 0 */
        return;
    }
    if (object_play_list(slot, stage5s_list(S5_LIST_SPARK)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity(slot);
    add_vy(o, -0x0018);
    if (o->frame >= 0x10)
        o->hitbox_on = 0;
}

/* @routine 09EC:8EA StartThenStepList: kind $25. In state 0 its record in sprite set 6; every frame its list.
   @routine 09ED:0EA StartThenStepList */
void stage5s_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 6;
    }
    (void)object_play_list(slot, stage5s_list(S5_LIST_STILL));
}

/* ---- kind $26: the swimmer ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t heading;                    /* 1: it swims left */
    uint8_t phase;                      /* its list and speed (0 to 2) */
    uint8_t wait;
    uint8_t base_y;
    uint8_t angle;                      /* its bob's angle */
} Stage5sSwimmer;
OBJECT_OWN_FITS(Stage5sSwimmer);

/* @routine 09EC:839: faces its heading and plays its phase's list. */
static void swimmer_face(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5sSwimmer *s = OBJECT_OWN(Stage5sSwimmer, o);

    o->facing_left = s->heading;
    (void)object_play_list(slot, stage5s_swimmer_list(s->phase));
}

/* @routine 09EC:8C3: its X speed by its phase and heading. */
static void swimmer_speed(unsigned slot)
{
    Stage5sSwimmer *s = OBJECT_OWN(Stage5sSwimmer, &g.objects[slot]);

    g.objects[slot].vx = stage5s_swimmer_vx(s->phase, s->heading);
}

/* @routine 09EC:886: it bobs about its base Y by the sine of its angle (3.99 pixels), shivers in the band X $80 to $9F on the map,
   and moves. */
static void swimmer_bob(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5sSwimmer *s = OBJECT_OWN(Stage5sSwimmer, o);
    uint8_t y;

    s->angle++;
    y = (uint8_t)((uint8_t)step_whole(scale_by_sine(s->angle, 0x03FF)) + s->base_y);
    /* only the pixel's low byte is set (the screen of its Y is the stream's place: live) */
    object_set_px_y_in_screen(o, y);
    if (y < 0xB0) {
        uint8_t map_x = (uint8_t)(object_px_x_in_screen(o) + scroll_px_in_screen(g.scroll_x[0]));

        if (map_x >= 0x80 && map_x < 0xA0)
            object_set_px_y_in_screen(o, (uint8_t)(object_px_y_in_screen(o) + (next_random(&g.random) & 0x03u) - 1u));
    }
    object_apply_velocity(slot);
}

/* @routine 09EC:86E: on to its next state and phase, its list restarted, a wait of $20. */
static void swimmer_next(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5sSwimmer *s = OBJECT_OWN(Stage5sSwimmer, o);

    o->state++;
    s->phase++;
    restart_list(o);
    s->wait = 0x20;
}

static void swimmer_swim(unsigned slot)
{
    swimmer_face(slot);
    swimmer_speed(slot);
    swimmer_bob(slot);
}

/*
 * @routine 09EC:7BC JumpByStateTable
 * @routine 09EC:7D8 StartTracker
 * @routine 09EC:7F2 SwayThenReact
 * @routine 09EC:7FE SwayOrAdvance
 * @routine 09ED:00C SwayThenFlip
 * @routine 09ED:01F SwayThenRestart
 * @routine 09ED:032 ClearAnimation
 * @routine 09ED:039 StepListByPhase
 * @routine 09ED:051 ReactAtWindowEdge
 * @routine 09ED:06E EnterNextAndReset
 * @routine 09ED:07D FlipSide
 * @routine 09ED:086 BobAndMove
 * @routine 09ED:0C3 SetSwaySpeed
 * WHAT IT DOES: Kind $26. Its record (sprite set 6, frame 2, its Y as its base, its start argument as its bob's angle). It swims,
 * bobbing, to near the screen's edge (X $20 or $E0 on the map), then turns: a phase of $20 frames, its heading reversed after the
 * second, and back to swimming.
 */
void stage5s_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5sSwimmer *s = OBJECT_OWN(Stage5sSwimmer, o);
    uint8_t map_x;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->sprite_set = 6;
        o->frame = 2;
        s->base_y = object_px_y_in_screen(o);
        s->angle = o->start_arg;
        break;
    case 1:
        swimmer_swim(slot);
        map_x = (uint8_t)(object_px_x_in_screen(o) + scroll_px_in_screen(g.scroll_x[0]));        /* @routine 09EC:851 */
        if (s->heading != 0 ? map_x < 0x20 : map_x >= 0xE0)
            if (o->state == 1)
                swimmer_next(slot);
        break;
    case 2:
        if (--s->wait == 0) {
            swimmer_next(slot);
            break;
        }
        swimmer_swim(slot);
        break;
    case 3:
        if (--s->wait == 0) {
            s->heading ^= 1u;
            swimmer_next(slot);
            s->phase = 1;
            break;
        }
        swimmer_swim(slot);
        break;
    case 4:
        if (--s->wait == 0) {
            swimmer_next(slot);
            o->state = 1;
            s->phase = 0;
            break;
        }
        swimmer_swim(slot);
        break;
    default:
        stage5_stop("JumpByStateTable", "state", (unsigned)(o->state), 5u);
        break;
    }
}

/* @routine 09EA:7A4 FollowPlayerHitbox: kind $27. Its record; then at the boss's place with a hitbox by the boss's frame.
   @routine 09EB:7A4 FollowPlayerHitbox */
void stage5s_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5sHitbox box;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    object_copy_place(BOSS, slot);
    box = stage5s_follower_hitbox((uint8_t)(g.objects[BOSS].frame - 5u));
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/* @routine 09EB:7D3: kind $28. Its record, its wait and frame by its slot; after the wait it rises, its Y speed falling $40 a
   frame, and is cleared above Y -$80.
   @routine 09EB:7EB StartNumberedPiece
   @routine 09EC:01A RiseAndClear
   @routine 09EC:011 CountdownNextStateC */
void stage5s_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t *wait = &OBJECT_OWN(Stage5sWaker, o)->wait;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        *wait = stage5s_bubble_wait(slot - 0x18u);
        o->frame = (uint8_t)(slot - 0x18u + 0x12u);
        break;
    case 1:
        if (--*wait == 0)
            o->state++;
        break;
    case 2:
        object_apply_velocity(slot);
        add_vy(o, -0x0040);
        if (above_minus_80(o))
            object_clear(slot);
        break;
    default:
        stage5_stop("JumpByStateTable09EB7D3", "state", (unsigned)(o->state), 3u);
        break;
    }
}

/* ---- kind $29: the boss's tail ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint16_t angle;                     /* its high byte the angle it follows at (the original's high byte came first) */
    uint16_t sway;                      /* its high byte the angle its sway's cosine is taken at */
    uint8_t step;                       /* its sway's step (its low three bits pick the step's size) */
} Stage5sTail;
OBJECT_OWN_FITS(Stage5sTail);

/* @routine 09EC:0F4: the first part keeps to the boss (offset by its facing, 8 down); each other part follows the one before at a
   speed of $0A along its angle. */
static void tail_follow(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (slot == 0x12u) {
        object_copy_place(BOSS, slot);
        o->vx = stage5s_tail_lead_vx(g.objects[BOSS].facing_left);      /* slot $12's tail part is started in an emptied slot and only */
        o->vy = 0x0800;                                                 /* these two writes touch its speeds before state 3: the fractions stay 0 */
        object_apply_velocity(slot);
        return;
    }
    object_copy_place(slot - 1u, slot);
    object_set_velocity_from_angle(o, angle_whole(OBJECT_OWN(Stage5sTail, o)->angle), 0x0A00);
    object_apply_velocity(slot);
}

/*
 * @routine 09EC:03C CheckThenJump09EC03C
 * @routine 09EC:125 ScatterBySlot09EC
 * @routine 09EC:170 FallThenClear09EC_170
 * @routine 09EC:06D StartChainLink
 * @routine 09EC:090 ChainCountdown
 * @routine 09EC:09C ChainSwings
 * WHAT IT DOES: Kind $29. Once the boss's state is $0A or more (and its own under 3) it falls away (state 3). Its record (an angle
 * of $41, its wait by its slot; slot $19's frame one on); after the wait it follows, facing as the boss, its angle swaying by the
 * cosine of a second angle that turns by the steps its count picks. Falling away: a speed by its slot, not hit-tested, falling $18 a
 * frame; cleared off the first screen down.
 */
void stage5s_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5sTail *t = OBJECT_OWN(Stage5sTail, o);

    if (g.objects[BOSS].state >= 0x0A && o->state < 3)                /* @routine 09EC:059 */
        o->state = 3;
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        t->angle = angle_with_whole(t->angle, 0x41);
        t->wait = stage5s_tail_wait(slot - 0x12u);
        if (slot == 0x19u)
            o->frame++;
        break;
    case 1:
        tail_follow(slot);
        if (--t->wait == 0)
            o->state++;
        break;
    case 2:
        tail_follow(slot);
        o->facing_left = g.objects[BOSS].facing_left;
        t->angle = (uint16_t)(t->angle + scale_by_cosine(angle_whole(t->sway), 0x0200));
        {
            uint16_t before = t->sway;

            t->sway = (uint16_t)(before + stage5s_tail_turn(t->step & 0x07u));
            if (t->sway < before)           /* the sway's angle went all the way round */
                t->step++;
        }
        break;
    case 3:
        if (o->substate == 0) {
            Stage5sSpeed fall = stage5s_tail_fall(slot - 0x12u);

            o->vx = fall.vx;
            o->vy = fall.vy;
            o->hitbox_on = 0;
            o->substate++;
            break;
        }
        add_vy(o, 0x0018);
        object_apply_velocity(slot);
        clear_off_screen(slot);
        break;
    default:
        stage5_stop("CheckThenJump09EC03C", "state", (unsigned)(o->state), 4u);
        break;
    }
}

/* @routine 09EC:18D: kind $2A. Its record and a step down and along its facing; then it falls ($10 a frame) through its list to Y
   $C0, where it is no longer hit-tested and plays its last list, cleared at its end.
   @routine 09EC:1A5 StartKickedPiece
   @routine 09EC:1BF FallStepAndLeave
   @routine 09EC:203 StepThenClear */
void stage5s_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->vx = stage5s_drop_vx(o->facing_left);        /* started by find_free: the fractions are 0 */
        o->vy = 0x1000;
        object_apply_velocity(slot);
        o->vy = 0;                                      /* the fraction was 0 */
        break;
    case 1:
        (void)object_play_list(slot, stage5s_list(S5_LIST_DROP_FALL));
        add_vy(o, 0x0010);
        object_apply_velocity_y(slot);
        if (object_px_y_in_screen(o) < 0xC0)
            break;
        o->hitbox_on = 0;
        restart_list(o);
        o->state++;
        break;
    case 2:
        if (object_play_list(slot, stage5s_list(S5_LIST_DROP_END)) == FRAME_LIST_ENDED)
            object_clear(slot);
        break;
    default:
        stage5_stop("JumpByStateTable09EC18D", "state", (unsigned)(o->state), 3u);
        break;
    }
}

/* @routine 09EC:223: kind $2B. Its record, wait and frame by its slot; after the wait it falls ($18 a frame) off the screen.
   @routine 09EC:25F FallThenClearOffScreen09EC
   @routine 09EC:23B LoadByPieceSlot09EC */
void stage5s_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t *wait = &OBJECT_OWN(Stage5sWaker, o)->wait;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        *wait = stage5s_bit_wait(slot - 0x20u);
        o->frame = (uint8_t)(slot - 0x20u + 0x38u);
        break;
    case 1:
        if (--*wait == 0)
            o->state++;
        break;
    case 2:
        add_vy(o, 0x0018);
        object_apply_velocity(slot);
        clear_off_screen(slot);
        break;
    default:
        stage5_stop("JumpByStateTable09EC223", "state", (unsigned)(o->state), 3u);
        break;
    }
}

/* @routine 09EC:27C LoadTwoSpeeds09EC: kind $2C. Its record, a first step and speeds by its slot; then its list, falling ($18 a
   frame) off the screen.
   @routine 09EC:2E5 ListFallThenClear09EC */
void stage5s_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        Stage5sSpeed s;
        unsigned n = slot - 0x25u;

        (void)object_load_record(slot);
        o->vx = stage5s_shard_step_x(n);        /* the slot was emptied just before it was started: the fractions are 0 */
        o->vy = stage5s_shard_step_y(n);
        object_apply_velocity(slot);
        s = stage5s_shard_speed(n);
        o->vx = s.vx;
        o->vy = s.vy;
        return;
    }
    (void)object_play_list(slot, stage5s_list(S5_LIST_SHARD));
    add_vy(o, 0x0018);
    object_apply_velocity(slot);
    clear_off_screen(slot);
}

/* @routine 09EC:768 RainKind9D_09EC: kind $2D. Its record at Y $C0 of the first screen; then at a random X each frame, every other
   frame a kind $9D: three times in four from slot $30, else from slot $50. */
void stage5s_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t *frames = &OBJECT_OWN(Stage5sWaker, o)->wait;
    int to;

    (*frames)++;
    if (o->state == 0) {
        (void)object_load_record(slot);
        object_set_x_screen(o, 0);                                      /* screen 0 (its pixel's low byte stays the stream's: live) */
        object_set_px_y(o, 0xC0);
        return;
    }
    object_set_px_x_in_screen(o, next_random(&g.random));        /* a random pixel across its screen: its screen and fraction stay */
    if ((*frames & 0x01u) != 0)
        return;
    if ((next_random(&g.random) & 0x03u) != 0)
        to = object_find_free(0x30u, 0x40u);
    else
        to = object_find_free(0x50u, 0x54u);
    if (to >= 0)
        object_start_at_place(0x9D, slot, (unsigned)to);
}

/* @routine 09EC:31A LoadThenRideSlot10_09EC: kind $2E. Its record; then at the boss's place, playing its list. */
void stage5s_kind_2e(unsigned slot)
{
    if (g.objects[slot].state == 0) {
        (void)object_load_record(slot);
        return;
    }
    object_copy_place(BOSS, slot);
    (void)object_play_list(slot, stage5s_list(S5_LIST_RIDER));
}

/* @routine 09EC:340 ScatterBit09EC: kind $2F. Its record, a random step along X, put at Y $C0, a random speed and frame; then it
   falls (no limit) off the screen. */
void stage5s_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        Stage5sSpeed s;

        (void)object_load_record(slot);
        o->vx = (int16_t)(((int)(next_random(&g.random) & 0x1Fu) - 0x10) * 0x100);       /* a fresh slot: the fraction is 0 */
        object_apply_velocity_x(slot);
        object_set_px_y(o, 0xC0);
        s = stage5s_scatter_speed(next_random(&g.random) & 0x0Fu);
        o->vx = s.vx;
        o->vy = s.vy;
        o->frame = (uint8_t)((next_random(&g.random) & 0x07u) + 0x46u);
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
    clear_off_screen(slot);
}

/* @routine 09EC:3D9 LoadFaceOrListClear09EC: kind $30. Its record facing at random; then at the boss's place through its list,
   cleared at its end. */
void stage5s_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->facing_left = next_random(&g.random) & 0x01u;
        return;
    }
    object_copy_place(BOSS, slot);
    if (object_play_list(slot, stage5s_list(S5_LIST_FLASH)) == FRAME_LIST_ENDED)
        object_clear(slot);
}
