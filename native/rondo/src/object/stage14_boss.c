/*
 * stage14_boss.c: zStage 14's flying creature of kinds $4A to $4C and the brute of kind $4D (the objects' overlay at sector 1619),
 * written from the reference C (src/rondo: stage0e_objects_c.c, hit_checks_b2.c, checked_jump_b2.c, jump_tables_b.c, calls_b.c,
 * calls_b2.c, calls_b7.c, calls_b11.c, calls_b12.c, calls_b15.c, calls_b19.c, calls_b21.c, calls_b25.c, calls_b39.c, calls_b41.c,
 * leaf_b3.c, leaf_b4.c, checked_jump_b.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage14_tables.h"
#include "math/math.h"
#include "object/stage14.h"
#include "object/stage5_level.h"
#include "player/player.h"

#define FIRST_SLOT_30 0x30u
#define END_SLOT_30 0x40u
#define HIT_DEAD 0x80u
#define DAMAGING_HIT 0x05
#define PLAYER_LAST_OWN 0x10u           /* the slots 1 to $F of the player's own objects */
#define SUB_MODE_STAGE_END 0x04

/* Table entries counted from the disc (sector 1619): the dispatch tables end where the next one or code begins. */
#define DRAGON_STATES 6u                /* $BF9B: $C080 $C089 $C0F0 $C1DB $C366 $C3F4, then code */
#define DRAGON_ATTACK_SUBSTATES 7u      /* $C1ED: $C1FB to $C30A, then code */
#define DRAGON_AIM_SUBSTATES 3u         /* $C378: $C37E $C3D2 $C3E3, then code */
#define BRUTE_STATES 6u                 /* $C5C2: $C630 $C644 $C654 $C6CA $C6E7 $C835, then code */
#define BRUTE_ACT_SUBSTATES 4u          /* $C6F9: $C701 $C71F $C78D $C7AA, then code */
#define DRAGON_STATE_FLAGS 8u           /* $BFD2 and $C058: 8 bytes each, then the next table */
#define BRUTE_FACE_STATES 16u           /* $C5E8 */
#define DRAGON_ARGS 2u                  /* $C1C8 (two points), $C308, $C362: by the start argument 0 or 1 */
#define HOLD_TARGETS 8u                 /* $C59A, then $C5A2 */
#define SHOT_HEADINGS 3u                /* $C4A0: slots $12 to $14, then $C4A3 */
#define BRUTE_PAIRS 2u                  /* $C6A2, $C789, $C7A2, $C7A6, $C4A3: by direction or facing */

static void stop(const char *where, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: stage14_boss.c %s: %u is past the %u entries of the table\n", where, value, limit);
    exit(1);
}

static unsigned checked(const char *where, unsigned value, unsigned limit)
{
    if (value >= limit)
        stop(where, value, limit);
    return value;
}

/* Kind $4A's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames of what it is doing */
    uint8_t frames;                     /* place 1 (work_e): counts every frame */
    uint8_t angle;                      /* place 2 (work_f): the heading it flies on */
    uint16_t speed;                     /* 8.8 */
    uint8_t flight;                     /* place 7 (work_k): frames of its flight before it dives */
    uint8_t near;                       /* place 8 (work_l): the slot of the strike it has found near it */
    uint8_t attacks;                    /* place 9 (work_m): attacks begun */
    uint8_t holding;                    /* place 10 (work_n): 1 once it holds the player */
    int8_t held_dx;                     /* the player's offset from it in X while it holds him: the difference of the low bytes (stage0e_objects_c.c:1078-1081) */
    int8_t held_dy;                     /* and in Y */
} Stage14DragonOwn;
OBJECT_OWN_FITS(Stage14DragonOwn);

#define DRAGON_STATE_WAIT 1
#define DRAGON_STATE_FLY 2
#define DRAGON_STATE_ATTACK 3
#define DRAGON_STATE_AIM 4
#define DRAGON_STATE_FALL 5
#define DRAGON_FLIGHT_FIRST 0xF0
#define DRAGON_FLIGHT 0xC0
#define DRAGON_ATTACK_SUBSTATE_SHOTS 4
#define DRAGON_LEVEL_WITH_PLAYER 0x18
#define DRAGON_BAT_KIND 0x4B
#define DRAGON_BAT_SLOT 0x12u
#define DRAGON_SHOT_KIND 0x4C
#define DRAGON_SHOT_FIRST 0x12u
#define DRAGON_SHOT_END 0x15u
#define DRAGON_SHOT_SOUND 0x2E
#define DRAGON_FLY_SOUND 0x22
#define DRAGON_DROP_KIND 0x9C
#define DRAGON_NEAR_SLOT_END 0x10u
#define DRAGON_NEAR_ACROSS 0x3C
#define DRAGON_NEAR_UP 0x30
#define DRAGON_SIDE_FROM 0x80
#define DRAGON_SIDE_UNTIL 0x70
#define DRAGON_HELD_BY_SLOT 0x16u       /* the slot whose X speed the held player takes */
#define DRAGON_HELD_VY (-0x0100)
#define DRAGON_HELD_FRAMES 2
#define DRAGON_HELD_Y 0x20
#define DRAGON_HELD_STEP_SIGN 0x80
#define DRAGON_TURN_STEP 4
#define DRAGON_TURN_MASK 0xFCu
#define DRAGON_SPEED_TOP 0x0240
#define DRAGON_SPEED_STEP 0x18
#define DRAGON_SLOW_STEP 0x10
#define DRAGON_SLOW_LEAST 0xE0
#define DRAGON_NEAR_POINT 0x08
#define DRAGON_FIRE_SPEED 0x0400u
#define DRAGON_AIM_SPEED 0x0600u
#define DRAGON_AIM_WAIT 0x0A
#define DRAGON_AIM_FLIGHT_WAIT 0x30
#define DRAGON_RISE_WAIT 0x18
#define DRAGON_TOSS_WAIT 0x40
#define DRAGON_TOSS_VY (-0x0700)
#define DRAGON_TOSS_STEP 3
#define DRAGON_FALL_STEP 0x14u
#define DRAGON_DROP_EVERY 0x07
#define DRAGON_WALK_EVERY 0x07

static Stage14DragonOwn *dragon_own(unsigned slot)
{
    return OBJECT_OWN(Stage14DragonOwn, &g.objects[slot]);
}

/*
 * @routine 161D:507 HoldPlayerOnLightHit161D
 * WHAT IT DOES: Outside sub-mode 4. With its place 10 clear, a hit of 1 to 4 taken this frame stores the player's offsets from it in X
 * and Y (low bytes) at places 11 and 12 and sets place 10. With it set the player is put at its place moved by those offsets; the X
 * offset steps a pixel toward the value its start argument picks (the table at $C59A, negated) and the Y offset toward $20; the player is
 * given slot $16's X speed and a Y speed of $FF00, and his pad is forced to 0 for 2 frames.
 * WAITS: no.
 */
static void dragon_hold_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *p = &g.objects[PLAYER_SLOT];
    Stage14DragonOwn *own = dragon_own(slot);
    int8_t off;

    if (g.game_sub_mode == SUB_MODE_STAGE_END)
        return;
    if (own->holding == 0) {
        if (o->hit_taken == 0 || o->hit_taken >= DAMAGING_HIT)
            return;
        own->held_dx = (int8_t)(object_px_x_in_screen(p) - object_px_x_in_screen(o));
        own->held_dy = (int8_t)(object_px_y_in_screen(p) - object_px_y_in_screen(o));
        own->holding = 1;
        return;
    }
    object_copy_place(slot, PLAYER_SLOT);
    object_set_vx_whole(p, own->held_dx);
    object_set_vy_whole(p, own->held_dy);
    object_apply_velocity(PLAYER_SLOT);
    off = (int8_t)(own->held_dx + stage14_hold_target(checked("hold target by its start argument", o->start_arg, HOLD_TARGETS)));
    if (off != 0)
        own->held_dx = (int8_t)(own->held_dx + stage14_hold_step(off < 0 ? 1u : 0u));
    off = (int8_t)(own->held_dy - DRAGON_HELD_Y);
    if (off != 0)
        own->held_dy = (int8_t)(own->held_dy + stage14_hold_step(off < 0 ? 1u : 0u));
    p->vx = g.objects[DRAGON_HELD_BY_SLOT].vx;
    p->vy = DRAGON_HELD_VY;
    player_force_pad(DRAGON_HELD_FRAMES, 0);
}

/*
 * @routine 161D:117 HeadForPointByArg161D
 * WHAT IT DOES: It faces the player's side; its list at $C1D0; it flies along its heading at its speed; its heading turns 4 (in
 * multiples of 4) toward the point its start argument picks (the table at $C1C8: X, and Y less the scroll's Y, each byte taken alone);
 * within 4 of that angle its speed grows by $18 to $0240, else it slows by $10 unless it is under $00E0.
 * WAITS: no.
 */
static void dragon_head_for_point(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DragonOwn *own = dragon_own(slot);
    Stage14Point point = stage14_dragon_point(checked("point by its start argument", o->start_arg, DRAGON_ARGS));
    uint16_t point_x = point.x;
    uint16_t point_y = point.y;
    uint8_t aim, now;

    o->facing_left = object_left_of_player(slot);
    (void)object_play_list(slot, stage14_list(S14_LIST_DRAGON_FLY));
    object_set_velocity_from_angle(o, own->angle, own->speed);
    object_apply_velocity(slot);
    /* The point's Y less the level Y scroll: the screens subtracted and the places within the screen subtracted apart, with no borrow
       between them (stage0e_objects_c.c:855-857). */
    {
        uint16_t scroll = scroll_level_y(0);

        uint8_t screen = (uint8_t)(level_screen(point_y) - level_screen(scroll));
        uint8_t in_screen = (uint8_t)(level_in_screen(point_y) - level_in_screen(scroll));

        point_y = (uint16_t)(screen * 256u + in_screen);
    }
    aim = angle_between(object_px_x(o), object_px_y(o), point_x, point_y);
    now = (uint8_t)(turn_angle_toward(own->angle, aim, DRAGON_TURN_STEP) & DRAGON_TURN_MASK);
    own->angle = now;
    if ((uint8_t)(now - aim + 4u) < DRAGON_NEAR_POINT) {
        /* The cap is the reference's two tests, each byte against the top's (stage0e_objects_c.c:200-207). */
        if ((uint8_t)step_whole((int16_t)own->speed) >= (uint8_t)step_whole((int16_t)DRAGON_SPEED_TOP) && step_fraction((int16_t)own->speed) >= step_fraction((int16_t)DRAGON_SPEED_TOP))
            own->speed = DRAGON_SPEED_TOP;
        else
            own->speed = (uint16_t)(own->speed + DRAGON_SPEED_STEP);
        return;
    }
    if (own->speed < DRAGON_SLOW_LEAST)     /* stage0e_objects_c.c:862 */
        return;
    own->speed = (uint16_t)(own->speed - DRAGON_SLOW_STEP);
}

/* @routine 161D:0BD StartKind4BAtListEnd161D: its list at $C0DB; when it ends a kind $4B starts at its place in slot $12 (emptied
   first) and the state goes on, substate 0. */
static void dragon_start_bat_at_list_end(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage14_list(S14_LIST_DRAGON_DIVE)) != FRAME_LIST_ENDED)
        return;
    object_clear(DRAGON_BAT_SLOT);
    object_start_at_place(DRAGON_BAT_KIND, slot, DRAGON_BAT_SLOT);
    o->state++;
    o->substate = 0;
}

/*
 * @routine 161D:089 WaitLevelWithPlayer161D
 * WHAT IT DOES: Kind $4A, state 1. It faces the player's side. Substate 0: its list at $C0B2; with the player under $18 away along Y its
 * animation restarts and the substate goes on. Any other substate: StartKind4BAtListEnd161D.
 * WAITS: no.
 */
static void dragon_wait_level(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->facing_left = object_left_of_player(slot);
    if (o->substate != 0) {
        dragon_start_bat_at_list_end(slot);
        return;
    }
    (void)object_play_list(slot, stage14_list(S14_LIST_DRAGON_WAIT));
    if (object_distance_y(slot).distance < DRAGON_LEVEL_WITH_PLAYER) {
        o->anim_step = 0;
        o->anim_timer = 0;
        o->substate++;
    }
}

/*
 * @routine 161D:0F0 CountDownThenState3_161D
 * WHAT IT DOES: Kind $4A, state 2. Every 8th frame sound $22 on the first screen; its flight counts down: while it lasts it heads for its
 * point (dragon_head_for_point); at its end its animation restarts, its flight is $C0, state 3, substate 4.
 * WAITS: no.
 */
static void dragon_fly(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DragonOwn *own = dragon_own(slot);

    if ((own->frames & 0x07u) == 0)
        object_sound_if_on_first_screen(DRAGON_FLY_SOUND, slot);
    if (--own->flight != 0) {
        dragon_head_for_point(slot);
        return;
    }
    o->anim_step = 0;
    o->anim_timer = 0;
    own->flight = DRAGON_FLIGHT;
    o->state = DRAGON_STATE_ATTACK;
    o->substate = DRAGON_ATTACK_SUBSTATE_SHOTS;
}

/* Substates of state 3 (@routine 161D:1DB JumpByPhaseTable161D1DB, the table at $C1ED: substates 0 to 6). */

/* @routine 161D:1FB ClearHoldSetRise161D: its hold cleared, its flight $C0, its Y speed $FC00, the next substate. */
static void dragon_rise(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DragonOwn *own = dragon_own(slot);

    own->holding = 0;
    own->flight = DRAGON_FLIGHT;
    o->vy = -0x0400;
    o->substate++;
}

/* @routine 161D:211 ListThenAim161D: it moves along Y while its list at $C238 plays; then it aims at the player at speed 4, its wait $30,
   the next substate. */
static void dragon_list_then_aim(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *p = &g.objects[PLAYER_SLOT];

    object_apply_velocity_y(slot);
    if (object_play_list(slot, stage14_list(S14_LIST_DRAGON_SWOOP)) != FRAME_LIST_ENDED)
        return;
    object_set_velocity_from_angle(o, angle_between(object_px_x(o), object_px_y(o), object_px_x(p), object_px_y(p)), DRAGON_FIRE_SPEED);
    dragon_own(slot)->wait = DRAGON_AIM_FLIGHT_WAIT;
    o->substate++;
}

/* @routine 161D:243 MoveWhileAbovePlayer161D: its list; it holds the player on a light hit and moves; once it holds him its wait is $30
   and substate 5; otherwise when it is not above the player, or its wait is out, its animation restarts, its wait is $18 and the next
   substate. */
static void dragon_move_while_above(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DragonOwn *own = dragon_own(slot);

    (void)object_play_list(slot, stage14_list(S14_LIST_DRAGON_SWOOP));
    dragon_hold_player(slot);
    object_apply_velocity(slot);
    if (own->holding != 0) {
        own->wait = DRAGON_AIM_FLIGHT_WAIT;
        o->substate = 5;
        return;
    }
    if (object_above_player(slot)) {
        if (--own->wait != 0)
            return;
    }
    o->anim_step = 0;
    o->anim_timer = 0;
    own->wait = DRAGON_RISE_WAIT;
    o->substate++;
}

/* @routine 161D:292 HeadForPointThenState2_161D: it heads for its point; when its wait is out, state 2, substate 0. */
static void dragon_head_then_fly(unsigned slot)
{
    Object *o = &g.objects[slot];

    dragon_head_for_point(slot);
    if (--dragon_own(slot)->wait == 0) {
        o->state = DRAGON_STATE_FLY;
        o->substate = 0;
    }
}

/* @routine 161D:2A3 ListThenThreeShots161D: its list at $C238; when it ends three kind $4C shots start at its place in slots $12 to $14
   (emptied first), facing as it does, each with sound $2E; state 2, substate 0. */
static void dragon_three_shots(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage14_list(S14_LIST_DRAGON_SWOOP)) != FRAME_LIST_ENDED)
        return;
    for (unsigned shot = DRAGON_SHOT_FIRST; shot < DRAGON_SHOT_END; shot++) {
        object_clear(shot);
        object_start_at_place(DRAGON_SHOT_KIND, slot, shot);
        g.objects[shot].facing_left = o->facing_left;
        sound_play(DRAGON_SHOT_SOUND);
    }
    o->state = DRAGON_STATE_FLY;
    o->substate = 0;
}

/* @routine 161D:2D5 RiseFacingByArg161D: its list; it holds the player on a light hit; it faces as its start argument picks (the table at
   $C308) and moves up a pixel a frame; when its wait is out its animation restarts and the next substate. */
static void dragon_rise_facing(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage14_list(S14_LIST_DRAGON_SWOOP));
    dragon_hold_player(slot);
    o->facing_left = stage14_dragon_facing(checked("facing by its start argument", o->start_arg, DRAGON_ARGS));
    o->vy = -0x0100;
    object_apply_velocity_y(slot);
    if (--dragon_own(slot)->wait == 0) {
        o->anim_step = 0;
        o->anim_timer = 0;
        o->substate++;
    }
}

/* @routine 161D:30A LaunchPlayerAtStep3_161D: before its animation's step 3 it holds the player on a light hit; its list at $C351; at its end
   its wait is $40 and substate 3; on the new frame that reaches step 3 the player's X speed is the table's at $C362 by its start argument
   and his Y speed $F900. */
static void dragon_launch_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *p = &g.objects[PLAYER_SLOT];
    FrameStep step;

    if (o->anim_step < DRAGON_TOSS_STEP)
        dragon_hold_player(slot);
    step = object_play_list(slot, stage14_list(S14_LIST_DRAGON_LAUNCH));
    if (step == FRAME_LIST_ENDED) {
        dragon_own(slot)->wait = DRAGON_TOSS_WAIT;
        o->substate = 3;
        return;
    }
    if (step != FRAME_CHANGED || o->anim_step != DRAGON_TOSS_STEP)
        return;
    p->vx = stage14_dragon_toss_vx(checked("toss speed by its start argument", o->start_arg, DRAGON_ARGS));
    p->vy = DRAGON_TOSS_VY;
}

static void dragon_attack(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: dragon_rise(slot); break;
    case 1: dragon_list_then_aim(slot); break;
    case 2: dragon_move_while_above(slot); break;
    case 3: dragon_head_then_fly(slot); break;
    case 4: dragon_three_shots(slot); break;
    case 5: dragon_rise_facing(slot); break;
    case 6: dragon_launch_player(slot); break;
    default: stop("kind $4A attack substate", g.objects[slot].substate, DRAGON_ATTACK_SUBSTATES);
    }
}

/*
 * @routine 161D:366 JumpByPhaseTable161D366 (the table at $C378: substates 0 to 2)
 * @routine 161D:37E AimAheadOfOwner161D
 * @routine 161D:3D2 MoveAndCount161D
 * @routine 161D:3E3 CountDown161D_3E3
 * WHAT IT DOES: Kind $4A, state 4. Substate 0: it aims at the hit box point of the slot its place 8 names (its X plus the box's offset,
 * turned by that object's facing, the offset taken as a byte), off by $A0 or $60 by a roll, at speed 6; its wait $0A; the next substate.
 * Substate 1: it moves; when its wait of 10 is out the substate goes on with a wait of 4. Substate 2: its wait counts down; at 0 its animation
 * restarts and state 2.
 * WAITS: no.
 */
static void dragon_aim(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DragonOwn *own = dragon_own(slot);
    const Object *other = &g.objects[checked("the slot of the strike it found", own->near, DRAGON_NEAR_SLOT_END)];
    uint8_t across = other->hitbox_dx;      /* added to the X as an unsigned byte (calls_b41.c:378-386) */
    uint16_t point_x;
    uint8_t aim;

    switch (o->substate) {
    case 0:
        if (other->facing_left != 0)
            across = (uint8_t)(0u - across);
        point_x = (uint16_t)(object_px_x(other) + across);
        aim = angle_between(object_px_x(o), object_px_y(o), point_x, object_px_y(other));
        object_set_velocity_from_angle(o, (uint8_t)(aim + stage14_dragon_aim_spread(next_random(&g.random) & 0x01u)),
                                       DRAGON_AIM_SPEED);
        own->wait = DRAGON_AIM_WAIT;
        o->substate++;
        break;
    case 1:
        object_apply_velocity(slot);
        if (--own->wait != 0)
            return;
        own->wait = 4;
        o->substate++;
        break;
    case 2:
        if (--own->wait != 0)
            return;
        o->anim_step = 0;
        o->anim_timer = 0;
        o->state = DRAGON_STATE_FLY;
        break;
    default:
        stop("kind $4A aim substate", o->substate, DRAGON_AIM_SUBSTATES);
    }
}

/*
 * @routine 161D:3F4 FallDroppingKind9C161D
 * WHAT IT DOES: Kind $4A, state 5. Its list at $C42D, $14 a frame on its Y speed and its move along Y; it goes once its Y's screen is not
 * 0; every 8th frame, with a free slot from $30, it leaves a kind $9C at its place.
 * WAITS: no.
 */
static void dragon_fall(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    (void)object_play_list(slot, stage14_list(S14_LIST_DRAGON_FALL));
    o->vy = (int16_t)((uint16_t)o->vy + DRAGON_FALL_STEP);
    object_apply_velocity_y(slot);
    if (object_px_y(o) >= 0x0100u) {
        object_clear(slot);
        return;
    }
    if ((dragon_own(slot)->frames & DRAGON_DROP_EVERY) != 0)
        return;
    to = object_find_free(FIRST_SLOT_30, END_SLOT_30);
    if (to < 0)
        return;
    object_start_at_place(DRAGON_DROP_KIND, slot, (unsigned)to);
}

/*
 * @routine 161C:7DA FindObjectNear161C
 * WHAT IT DOES: Looks through slots 1 to $F for an object on the first screen whose hit box point (its X plus its box's X offset,
 * negated facing left) is under $3C across and under $30 along Y from this object (the low bytes); the first goes in its place 8.
 * WAITS: no.
 */
static bool dragon_find_near(unsigned slot)
{
    const Object *o = &g.objects[slot];

    for (unsigned other = 1; other < DRAGON_NEAR_SLOT_END; other++) {
        const Object *t = &g.objects[other];
        uint8_t across, dy;

        if (t->kind == 0)
            continue;
        if (object_px_x(t) >= 0x0100u || object_px_y(t) >= 0x0100u)    /* x_hi | y_hi != 0 (stage0e_objects_c.c:693-695) */
            continue;
        across = t->hitbox_dx;
        if (t->facing_left != 0)
            across = (uint8_t)(0u - across);
        /* the low bytes alone (stage0e_objects_c.c:700-717) */
        across = (uint8_t)(object_px_x_in_screen(t) + across);
        across = across >= object_px_x_in_screen(o) ? (uint8_t)(across - object_px_x_in_screen(o)) : (uint8_t)(object_px_x_in_screen(o) - across);
        if (across >= DRAGON_NEAR_ACROSS)
            continue;
        dy = object_px_y_in_screen(t) >= object_px_y_in_screen(o) ? (uint8_t)(object_px_y_in_screen(t) - object_px_y_in_screen(o)) : (uint8_t)(object_px_y_in_screen(o) - object_px_y_in_screen(t));
        if (dy >= DRAGON_NEAR_UP)
            continue;
        dragon_own(slot)->near = (uint8_t)other;
        return true;
    }
    return false;
}

/*
 * @routine 161C:7A7 HitCheckByState161C
 * WHAT IT DOES: In state 2 (the table at $BFD2) with its X and Y screens both 0, when a strike of the player's is near it
 * (dragon_find_near): its animation restarts, state 4, substate 0.
 * WAITS: no.
 */
static void dragon_check_strike(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state >= DRAGON_STATE_FLAGS)
        stop("kind $4A state against the strike table", o->state, DRAGON_STATE_FLAGS);
    if (stage14_dragon_hit_allowed(o->state) == 0)
        return;
    if (object_px_x(o) >= 0x0100u || object_px_y(o) >= 0x0100u)    /* x_hi | y_hi != 0 (calls_b34.c:711-714) */
        return;
    if (!dragon_find_near(slot))
        return;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = DRAGON_STATE_AIM;
    o->substate = 0;
}

/*
 * @routine 161D:02A StartByPlayerSide161D
 * WHAT IT DOES: When the player is on its side (his X low from $80 with a start argument of 0, under $70 otherwise) and its state is one
 * the table at $C058 allows (2 and 4): its animation restarts, its attacks count on, state 3, substate 0.
 * WAITS: no.
 */
static void dragon_start_by_side(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t player_x = object_px_x_in_screen(&g.objects[PLAYER_SLOT]);     /* x_lo alone (hit_checks_b2.c:203-210) */

    if (o->start_arg == 0) {
        if (player_x < DRAGON_SIDE_FROM)
            return;
    } else if (player_x >= DRAGON_SIDE_UNTIL) {
        return;
    }
    if (o->state >= DRAGON_STATE_FLAGS)
        stop("kind $4A state against the side table", o->state, DRAGON_STATE_FLAGS);
    if (stage14_dragon_side_allowed(o->state) == 0)
        return;
    o->anim_step = 0;
    o->anim_timer = 0;
    dragon_own(slot)->attacks++;
    o->state = DRAGON_STATE_ATTACK;
    o->substate = 0;
}

/*
 * @routine 161D:060 HitStopToState5_161D
 * WHAT IT DOES: Under state 5, once hit: no Y speed, no hit box, state 5, substate 0.
 * WAITS: no.
 */
static void dragon_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state >= DRAGON_STATE_FALL || (o->hit_status & HIT_DEAD) == 0)
        return;
    o->vy = 0;
    o->hitbox_on = 0;
    o->state = DRAGON_STATE_FALL;
    o->substate = 0;
}

/*
 * @routine 161C:77D ChecksThenByState161C (the table at $BF9B: states 0 to 5)
 * @routine 161D:080 LoadThenSet161D_080
 * WHAT IT DOES: Kind $4A, the flying creature. Each frame its frame count counts on and the three checks run (a strike near, the player's
 * side, a hit); then by state: 0 its record and a flight of $F0; 1 it waits for the player level with it and calls its bat; 2 it flies;
 * 3 it attacks (swoops, holds and throws the player, or shoots); 4 it aims at the strike; 5 it falls.
 * WAITS: no.
 */
void stage14_kind_4a(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DragonOwn *own = dragon_own(slot);

    own->frames++;
    dragon_check_strike(slot);
    dragon_start_by_side(slot);
    dragon_hit(slot);
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        own->flight = DRAGON_FLIGHT_FIRST;
        break;
    case DRAGON_STATE_WAIT: dragon_wait_level(slot); break;
    case DRAGON_STATE_FLY: dragon_fly(slot); break;
    case DRAGON_STATE_ATTACK: dragon_attack(slot); break;
    case DRAGON_STATE_AIM: dragon_aim(slot); break;
    case DRAGON_STATE_FALL: dragon_fall(slot); break;
    default: stop("kind $4A state", o->state, DRAGON_STATES);
    }
}

#define BAT_DROP_WHOLE 0x20
#define BAT_SPEED 0x0380u

/*
 * @routine 161D:43A LoadAimThenList161D
 * WHAT IT DOES: Kind $4B, the bat the flying creature calls. State 0: its record; 32 lower (its Y speed's high byte $20 and a move
 * along Y); it aims at the player at speed $0380. After that: its list at $C46A and its move.
 * WAITS: no.
 */
void stage14_kind_4b(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *p = &g.objects[PLAYER_SLOT];

    if (o->state != 0) {
        (void)object_play_list(slot, stage14_list(S14_LIST_BAT));
        object_apply_velocity(slot);
        return;
    }
    (void)object_load_record(slot);
    object_set_vy_whole(o, BAT_DROP_WHOLE);
    object_apply_velocity_y(slot);
    object_set_velocity_from_angle(o, angle_between(object_px_x(o), object_px_y(o), object_px_x(p), object_px_y(p)), BAT_SPEED);
}

/* Kind $4C's own state: the shot that curves toward the player. */
typedef OBJECT_OWN_VIEW {
    uint8_t heading;                    /* place 0 (work_d) */
    uint16_t speed;                     /* 8.8 */
    uint8_t life;                       /* place 3 (work_g): frames before it becomes kind $9C */
} Stage14ShotOwn;
OBJECT_OWN_FITS(Stage14ShotOwn);

#define SHOT_SLOT_FIRST 0x12u
#define SHOT_SPEED_START 0x0200u
#define SHOT_LIFE 0xF0
#define SHOT_SPEED_STEP 0x0010u
#define SHOT_TURN_STEP 1

/*
 * @routine 161D:47B LoadBySlot161D
 * @routine 161D:4A5 HomeUntilCount161D
 * WHAT IT DOES: Kind $4C, a shot of the flying creature. State 0: its record; its heading from the table at $C4A0 by its slot less $12
 * plus the one at $C4A3 by its facing; its speed $0200; its life $F0. After that: its life counts down and at 0 it becomes kind $9C from
 * state 0; its list at $C4FE; it moves along its heading at its speed, which grows by $10; on every other frame its heading turns 1
 * toward the player.
 * WAITS: no.
 */
void stage14_kind_4c(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14ShotOwn *own = OBJECT_OWN(Stage14ShotOwn, o);
    const Object *p = &g.objects[PLAYER_SLOT];

    if (o->state == 0) {
        (void)object_load_record(slot);
        own->heading = (uint8_t)(stage14_bat_heading(checked("shot heading by its slot", slot - SHOT_SLOT_FIRST, SHOT_HEADINGS)) +
                                stage14_bat_turn(checked("shot turn by its facing", o->facing_left, BRUTE_PAIRS)));
        own->speed = SHOT_SPEED_START;
        own->life = SHOT_LIFE;
        return;
    }
    if (--own->life == 0) {
        o->kind = DRAGON_DROP_KIND;
        o->state = 0;
        return;
    }
    (void)object_play_list(slot, stage14_list(S14_LIST_SPARK));
    object_set_velocity_from_angle(o, own->heading, own->speed);
    object_apply_velocity(slot);
    own->speed = (uint16_t)(own->speed + SHOT_SPEED_STEP);
    if ((own->life & 0x01u) != 0)
        return;
    own->heading = turn_angle_toward(own->heading, angle_between(object_px_x(o), object_px_y(o), object_px_x(p), object_px_y(p)),
                                     SHOT_TURN_STEP);
}

/* Kind $4D's own state: the brute. */
typedef OBJECT_OWN_VIEW {
    uint8_t direction;                  /* place 1 (work_e): the pick of its walk's X speed: 0 right, 1 left */
    uint8_t frames;                     /* place 2 (work_f): counts every frame */
    uint8_t acts;                       /* place 3 (work_g): counts its acts: picks the count of its walk and its next act */
    uint8_t walk;                       /* place 4 (work_h): frames of its walk before it turns to the other state */
} Stage14BruteOwn;
OBJECT_OWN_FITS(Stage14BruteOwn);

#define BRUTE_STATE_LOAD 0
#define BRUTE_STATE_WAKE 1
#define BRUTE_STATE_ATTACK 2
#define BRUTE_STATE_BACK_OFF 3
#define BRUTE_STATE_ACT 4
#define BRUTE_STATE_BURST 5
#define BRUTE_PARTNER(slot) ((slot) + 1u)   /* the kind $4E in the next slot */
#define BRUTE_WALK_START 0xC0
#define BRUTE_NEXT_KIND 0x4E
#define BRUTE_WAKE_NEAR 0x68
#define BRUTE_ATTACK_NEAR 0x4C
#define BRUTE_BACK_OFF_FAR 0x74
#define BRUTE_WALK_HEIGHT 0x0C
#define BRUTE_FACE_EVERY 0x07
#define BRUTE_LUNGE_FROM 0x07
#define BRUTE_LUNGE_END 0x0B
#define BRUTE_LUNGE_SOUND_STEP 0x08
#define BRUTE_LUNGE_SOUND 0x87
#define BRUTE_LUNGE_SOUND_B 0x1A
#define BRUTE_SLIDE_FROM 0x09
#define BRUTE_SLIDE_END 0x0E
#define BRUTE_SLIDE_SOUND_STEP 0x09
#define BRUTE_SLIDE_SOUND_TIMER 0x10
#define BRUTE_SLIDE_SOUND 0x1F
#define BURST_KIND 0x4F
#define BURST_SOUND 0x88
#define BURST_PIECES 6

/*
 * @routine 161D:630 LoadAndStartNext161D
 * WHAT IT DOES: Kind $4D, state 0. Its record, its walk $C0 frames, the next slot emptied and a kind $4E started there at its place.
 * WAITS: no.
 */
static void brute_load(unsigned slot)
{
    (void)object_load_record(slot);
    OBJECT_OWN(Stage14BruteOwn, &g.objects[slot])->walk = BRUTE_WALK_START;
    object_clear(BRUTE_PARTNER(slot));
    object_start_at_place(BRUTE_NEXT_KIND, slot, BRUTE_PARTNER(slot));
}

/*
 * @routine 161D:66F ListSpeedProbe161D
 * WHAT IT DOES: Its list at $C695; its X speed from the table at $C6A2 by its direction; it moves along X and turns at a ledge or a wall
 * (probe height $0C; the turn is not used).
 * WAITS: no.
 */
static void brute_walk(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage14_list(S14_LIST_BRUTE_WALK));
    o->vx = stage14_brute_walk_vx(checked("walk speed by its direction", OBJECT_OWN(Stage14BruteOwn, o)->direction, BRUTE_PAIRS));
    (void)object_bounce_at_walls(slot, BRUTE_WALK_HEIGHT);
}

/*
 * @routine 161D:6A6 CountThenState4_161D
 * WHAT IT DOES: Its walk counts down (false); at 0 it goes to state 4, substate 0, and its walk is the table's at $C6C6 by its place 3's
 * low two bits (true).
 * WAITS: no.
 */
static bool brute_count(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14BruteOwn *own = OBJECT_OWN(Stage14BruteOwn, o);

    if (own->walk != 0) {
        own->walk--;
        return false;
    }
    o->state = BRUTE_STATE_ACT;
    o->substate = 0;
    own->walk = stage14_brute_count(own->acts & 0x03u);
    return true;
}

/* @routine 161D:654 TurnToAttack161D: it walks, its direction its facing; its walk counts; unless that ended it, with the player under
   $4C away it goes to state 3. */
static void brute_toward(unsigned slot)
{
    Object *o = &g.objects[slot];

    brute_walk(slot);
    OBJECT_OWN(Stage14BruteOwn, o)->direction = o->facing_left;
    if (brute_count(slot))
        return;
    if (object_distance_x(slot).distance >= BRUTE_ATTACK_NEAR)
        return;
    o->state = BRUTE_STATE_BACK_OFF;
}

/* @routine 161D:6CA TurnToBackOff161D: it walks, its direction the other of its facing; its walk counts; unless that ended it, with the
   player $74 or more away it goes to state 2. */
static void brute_back_off(unsigned slot)
{
    Object *o = &g.objects[slot];

    brute_walk(slot);
    OBJECT_OWN(Stage14BruteOwn, o)->direction = (uint8_t)(o->facing_left ^ 1u);
    if (brute_count(slot))
        return;
    if (object_distance_x(slot).distance < BRUTE_BACK_OFF_FAR)
        return;
    o->state = BRUTE_STATE_ATTACK;
}

/* @routine 161D:701 SubstateByCount161D: its animation restarts; its substate the table's at $C717 by its place 3's low three bits,
   which counts on. */
static void brute_pick_act(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14BruteOwn *own = OBJECT_OWN(Stage14BruteOwn, o);

    o->anim_step = 0;
    o->anim_timer = 0;
    o->substate = stage14_brute_substate(own->acts & 0x07u);
    own->acts++;
}

/* @routine 161D:71F ListLunge161D: its list at $C766; at its end state 3, substate 0. At its steps 7 to 10: at step 8 sound $87 and sound
   $1A on the first screen; its X speed from the table at $C789 by its facing; and a move along X turning at a ledge or a wall (probe
   height $0C). */
static void brute_lunge(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage14_list(S14_LIST_BRUTE_LUNGE)) == FRAME_LIST_ENDED) {
        o->state = BRUTE_STATE_BACK_OFF;
        o->substate = 0;
        return;
    }
    if (o->anim_step < BRUTE_LUNGE_FROM || o->anim_step >= BRUTE_LUNGE_END)
        return;
    if (o->anim_step == BRUTE_LUNGE_SOUND_STEP) {
        sound_play(BRUTE_LUNGE_SOUND);
        object_sound_if_on_first_screen(BRUTE_LUNGE_SOUND_B, slot);
    }
    o->vx = stage14_brute_lunge_vx(checked("lunge speed by its facing", o->facing_left, BRUTE_PAIRS));
    (void)object_bounce_at_walls(slot, BRUTE_WALK_HEIGHT);
}

/* @routine 161D:78D SpeedByFacing161D: its X speed the table's at $C7A2 by its facing; the next substate. */
static void brute_speed(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->vx = stage14_brute_slide_vx(checked("slide speed by its facing", o->facing_left, BRUTE_PAIRS));
    o->substate++;
}

/* @routine 161D:7AA SlideWhileList161D: its list at $C80C; at its end state 3, substate 0. At its steps 9 to 13: at step 9 with its timer
   $10 sound $1F on the first screen; while it moves it turns back at a ledge or a wall by stopping (probe height $0C), else its X speed
   eases by the table's at $C7A6 by its facing. */
static void brute_slide(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage14_list(S14_LIST_BRUTE_SLIDE)) == FRAME_LIST_ENDED) {
        o->state = BRUTE_STATE_BACK_OFF;
        o->substate = 0;
        return;
    }
    if (o->anim_step < BRUTE_SLIDE_FROM || o->anim_step >= BRUTE_SLIDE_END)
        return;
    if (o->anim_step == BRUTE_SLIDE_SOUND_STEP && o->anim_timer == BRUTE_SLIDE_SOUND_TIMER)
        object_sound_if_on_first_screen(BRUTE_SLIDE_SOUND, slot);
    if (o->vx == 0)
        return;
    if (object_bounce_at_walls(slot, BRUTE_WALK_HEIGHT)) {
        o->vx = 0;
        return;
    }
    o->vx = (int16_t)(o->vx + stage14_brute_slide_ease(checked("slide ease by its facing", o->facing_left, BRUTE_PAIRS)));
}

/*
 * @routine 161D:6E7 JumpByPhaseTable161D6E7 (the table at $C6F9: substates 0 to 3)
 * WHAT IT DOES: Kind $4D, state 4. Substate 0 picks its act, 1 lunges, 2 sets its slide's speed, 3 slides.
 * WAITS: no.
 */
static void brute_act(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: brute_pick_act(slot); break;
    case 1: brute_lunge(slot); break;
    case 2: brute_speed(slot); break;
    case 3: brute_slide(slot); break;
    default: stop("kind $4D act substate", g.objects[slot].substate, BRUTE_ACT_SUBSTATES);
    }
}

/*
 * @routine 161E:035 ListThenBurstSix161E
 * WHAT IT DOES: Kind $4D, state 5. Its list at $C86A; at its end sound $88, six kind $4F started at its place in free slots from $30
 * (as many as there are), facing as it does, numbered 0 to 5, and it goes.
 * WAITS: no.
 */
static void brute_burst(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (object_play_list(slot, stage14_list(S14_LIST_BRUTE_BURST)) != FRAME_LIST_ENDED)
        return;
    sound_play(BURST_SOUND);
    for (unsigned n = 0; n < BURST_PIECES; n++) {
        int to = object_find_free(FIRST_SLOT_30, END_SLOT_30);

        if (to < 0)
            break;
        object_start_at_place(BURST_KIND, slot, (unsigned)to);
        g.objects[to].facing_left = o->facing_left;
        g.objects[to].start_arg = (uint8_t)n;
    }
    object_clear(slot);
}

/* @routine 161D:5CE FaceThePlayerEvery8_161D: every 8th count of its frames, in the states the table at $C5E8 marks (2 and 3), it faces
   away from the player's side. */
static void brute_face(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((OBJECT_OWN(Stage14BruteOwn, o)->frames & BRUTE_FACE_EVERY) != 0)
        return;
    if (o->state >= BRUTE_FACE_STATES)
        stop("kind $4D state against the facing table", o->state, BRUTE_FACE_STATES);
    if (stage14_brute_face_state(o->state) == 0)
        return;
    o->facing_left = (uint8_t)(object_left_of_player(slot) ^ 1u);
}

/* @routine 161D:5F8 HalveWhenHit161D: outside state 4 a hit of 5 or more halves its walk. */
static void brute_halve(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == BRUTE_STATE_ACT)
        return;
    if (o->hit_taken >= DAMAGING_HIT)
        OBJECT_OWN(Stage14BruteOwn, o)->walk >>= 1;
}

/* @routine 161D:60A HitStopAndClearNext161D: once hit, under state 5: the next slot emptied, no hit box, its animation restarted, state 5. */
static void brute_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & HIT_DEAD) == 0 || o->state >= BRUTE_STATE_BURST)
        return;
    object_clear(BRUTE_PARTNER(slot));
    o->hitbox_on = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = BRUTE_STATE_BURST;
    o->substate = 0;
}

/*
 * @routine 161D:5A4 CheckedJump161D5A4 (the table at $C5C2: states 0 to 5; its count at place 2 counts on first, then the three checks)
 * @routine 161D:644 StateOnWhenHitOrNear161D
 * WHAT IT DOES: Kind $4D, the brute with a partner (kind $4E). State 0 loads, 1 waits until it is hit or the player is under $68 away,
 * 2 walks toward the player, 3 walks away, 4 acts (a lunge or a slide), 5 bursts into kind $4F pieces.
 * WAITS: no.
 */
void stage14_kind_4d(unsigned slot)
{
    Object *o = &g.objects[slot];

    OBJECT_OWN(Stage14BruteOwn, o)->frames++;
    brute_face(slot);
    brute_halve(slot);
    brute_hit(slot);
    switch (o->state) {
    case BRUTE_STATE_LOAD: brute_load(slot); break;
    case BRUTE_STATE_WAKE:
        if (o->hit_taken == 0 && object_distance_x(slot).distance >= BRUTE_WAKE_NEAR)
            break;
        o->state++;
        break;
    case BRUTE_STATE_ATTACK: brute_toward(slot); break;
    case BRUTE_STATE_BACK_OFF: brute_back_off(slot); break;
    case BRUTE_STATE_ACT: brute_act(slot); break;
    case BRUTE_STATE_BURST: brute_burst(slot); break;
    default: stop("kind $4D state", o->state, BRUTE_STATES);
    }
}
