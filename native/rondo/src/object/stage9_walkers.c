/*
 * stage9_walkers.c: stage 9's spawner (kind $2B), the walker that comes in at a side of the screen (kind $2C) and the rider it brings
 * in the slot after it (kind $2D), which hops off at the player. Written from the reference C (src/rondo: enemies_l8_st20.c,
 * calls_b26.c, calls_b9.c, calls_b2.c, calls_b15.c, calls_b6.c, hit_checks_b.c, calls_b8.c, calls_b43.c, calls_b38.c, calls_b36.c,
 * leaf_b2.c, calls_b5.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "data/stage9_tables.h"
#include "math/math.h"
#include "object/stage9.h"
#include "player/player.h"

/* A state or substate the routine has no case for stops the run with a message (it is not handled silently). */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u is past the last handled one (%u)\n", routine, what, value, limit);
    exit(1);
}

#define HIT_DEAD 0x80u
#define HIT_FRAME 0x05

/* ---- kind $2B: the spawner ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames before it starts the next */
    uint8_t aim;                        /* from $80 it starts no group */
} Stage9Spawner;
OBJECT_OWN_FITS(Stage9Spawner);
#define SPAWNER_GATE_SLOT 0x54u         /* while the object at slot $54 shows frame 4 it starts nothing */
#define SPAWNER_GATE_FRAME 0x04
#define WALKER_KIND 0x2C
#define WALKER_FIRST_SLOT 0x1Au         /* a walker goes in the first empty of $1A, $1C, $1E */
#define WALKER_END_SLOT 0x20u
#define WALKER_WAIT_BASE 0x50u          /* then a wait of $50 to $8F */
#define SPAWNER_FAR_KIND 0xCB
#define SPAWNER_FAR_WAIT 0x80
#define SIDE_KIND 0x49
#define GROUP 4u                        /* four from a group of four empty slots from $20 */
#define GROUP_FIRST_SLOT 0x20u
#define GROUP_END_SLOT 0x40u
#define GROUP_WAIT 0xF0

/*
 * @routine 0EBD:2A7 SpawnerByKindAndScreen
 * WHAT IT DOES: Kind $2B. Its record. While the object at slot $54 shows frame 4 nothing; while its wait counts, nothing. Then by
 * its start argument: 0, on scroll screens 2 and 4, a walker (kind $2C) in the first empty of slots $1A, $1C and $1E, and a wait of
 * $50 to $8F at random; 2, a kind $CB in a free slot from $30, and a wait of $80; else, with its aim under $80, four kinds $49 in the
 * first group of four empty slots from $20, each cleared, their wait entries 3, 2, 1, 0, their rise entry one random pick of 0 to 3,
 * and a wait of $F0.
 * WAITS: no.
 */
void stage9_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Spawner *s = OBJECT_OWN(Stage9Spawner, o);
    unsigned at;
    uint8_t screen, rise;
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (g.objects[SPAWNER_GATE_SLOT].frame == SPAWNER_GATE_FRAME)
        return;
    if (s->wait != 0) {
        s->wait--;
        return;
    }
    if (o->start_arg == 0) {
        screen = g.x_hi_screen[0];
        if (screen < 2 || screen == 3 || screen >= 5)
            return;
        for (at = WALKER_FIRST_SLOT; g.objects[at].kind != 0; at += 2u) {
            if (at + 2u >= WALKER_END_SLOT)
                return;
        }
        object_start_at_place(WALKER_KIND, slot, at);
        s->wait = (uint8_t)((next_random(&g.random) & 0x3Fu) + WALKER_WAIT_BASE);
        return;
    }
    if (o->start_arg == 2) {
        to = object_find_free(0x30, 0x40);
        if (to < 0)
            return;
        object_start_at_place(SPAWNER_FAR_KIND, slot, (unsigned)to);
        s->wait = SPAWNER_FAR_WAIT;
        return;
    }
    if (s->aim >= 0x80u)
        return;
    for (at = GROUP_FIRST_SLOT;; at += GROUP) {
        if ((g.objects[at].kind | g.objects[at + 1u].kind | g.objects[at + 2u].kind | g.objects[at + 3u].kind) == 0)
            break;
        if (at + GROUP >= GROUP_END_SLOT)
            return;
    }
    rise = (uint8_t)(next_random(&g.random) & 0x03u);
    for (unsigned left = GROUP; left != 0; left--, at++) {
        Stage9Side *side;

        object_clear(at);
        object_start_at_place(SIDE_KIND, slot, at);
        side = OBJECT_OWN(Stage9Side, &g.objects[at]);
        side->wait_pick = (uint8_t)(left - 1u);
        side->rise_pick = rise;
    }
    s->wait = GROUP_WAIT;
}

/* ---- kind $2C: the walker ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counted on each frame */
    uint8_t rider;                      /* the rider's slot */
    bool noted;                         /* the player came within $30 */
    bool let_go;                        /* its rider was let go (it no longer notes the player) */
} Stage9Walker;
OBJECT_OWN_FITS(Stage9Walker);
#define RIDER_KIND 0x2D
#define WALKER_NEAR 0x30u
#define WALKER_MIDDLE_FROM 0x40u        /* with the player between X low $40 and $C0 its side is random */
#define WALKER_MIDDLE_END 0xC0u

enum WalkerState { WALKER_LOAD, WALKER_WALK, WALKER_PAUSE, WALKER_DROP, WALKER_FALL };

/*
 * @routine 0EBD:484 LoadAtSideWithPartner0EBD
 * WHAT IT DOES: Its record; it comes in at the side the player is far from (a random side with him in the middle third), moving in,
 * at a random height of eight, facing him; the rider (kind $2D, its facing, this slot its start argument) in the slot after it, or,
 * with that slot taken, it goes.
 */
static void walker_load(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Walker *w = OBJECT_OWN(Stage9Walker, o);
    uint8_t player_x = object_px_x_in_screen(&g.objects[PLAYER_SLOT]);
    unsigned side, partner = slot + 1u;

    (void)object_load_record(slot);
    if (player_x < WALKER_MIDDLE_END && player_x >= WALKER_MIDDLE_FROM)
        side = next_random(&g.random);
    else
        side = player_x >> 7;
    object_set_px_x(o, stage9_walker_side_x(side));
    o->vx = stage9_walker_side_vx(side);
    object_set_px_y(o, stage9_walker_height(next_random(&g.random) & 7u));     /* Y screen 0, the height; the fraction is the stream's 0 */
    o->facing_left = object_left_of_player(slot);
    if (g.objects[partner].kind != 0) {
        object_clear(slot);
        return;
    }
    object_clear(partner);
    object_start_at_place(RIDER_KIND, slot, partner);
    g.objects[partner].facing_left = o->facing_left;
    g.objects[partner].start_arg = (uint8_t)slot;
    w->rider = (uint8_t)partner;
}

/*
 * @routine 0EBD:428 CheckedJump0EBD428 (the table at $C443: states 0 to 4)
 * @routine 0EBD:44D MarkWhenPlayerNear0EBD
 * @routine 0EBD:45F HitToState4Frame0EBD
 * @routine 0EBD:502 WalkListThenState0EBD
 * @routine 0EBD:536 ListThenStep0EBD_536
 * @routine 0EBD:547 ListThenResetOther0EBD
 * WHAT IT DOES: Kind $2C. It counts its frames; until let go of, notes the player coming within $30; hit before state 4 it falls
 * (frame 5, no Y speed, not hit-tested). State 1: it walks with its list; noted, it drops its rider (state 3); let go of, one time in
 * 128 it pauses (state 2: its list once, then back). State 3: its end list, then its rider's start argument 0, let go of, walking.
 * State 4: it falls, dropping embers.
 * WAITS: no.
 */
void stage9_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Walker *w = OBJECT_OWN(Stage9Walker, o);

    w->frames++;
    if (!w->let_go && object_distance_x(slot).distance < WALKER_NEAR)
        w->noted = true;
    if (o->state < WALKER_FALL && (o->hit_status & HIT_DEAD) != 0) {
        o->frame = HIT_FRAME;
        o->vy = 0;
        o->state = WALKER_FALL;
        o->substate = 0;
        o->hitbox_on = 0;
    }
    switch (o->state) {
    case WALKER_LOAD:
        walker_load(slot);
        break;
    case WALKER_WALK:
        object_apply_velocity_x(slot);
        (void)object_play_list(slot, stage9_flyer_spin_list());
        if (w->noted) {
            o->state = WALKER_DROP;
            break;
        }
        if (!w->let_go)
            break;
        if ((next_random(&g.random) & 0x7Fu) != 0)
            break;
        o->state++;
        break;
    case WALKER_PAUSE:
        if (object_play_list(slot, stage9_flyer_wait_list()) != FRAME_LIST_ENDED)
            break;
        o->state--;
        break;
    case WALKER_DROP:
        if (object_play_list(slot, stage9_walker_end_list()) != FRAME_LIST_ENDED)
            break;
        g.objects[w->rider].start_arg = 0;
        w->noted = false;
        w->let_go = true;
        o->state = WALKER_WALK;
        break;
    case WALKER_FALL:
        stage9_fall_and_drop_embers(slot, w->frames);
        break;
    default:                            /* the table at $C443 (checked_jump_b.c:120) has entries for states 0 to 4 only */
        stop_unhandled("stage9_kind_2c", "state", o->state, WALKER_FALL);
        break;
    }
}

/* ---- kind $2D: the rider ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t act;                        /* its hop, 0 to 4, the row of its speeds */
} Stage9Rider;
OBJECT_OWN_FITS(Stage9Rider);
#define RIDER_ATTR 0x8C
#define RIDER_NEAR 0x60u
#define RIDER_BELOW_SPEED 0x1400        /* it rides 20 below its walker (its Y speed, one step) */
#define RIDER_WEAK_ACT 0x02             /* a weak hit's hop */
#define RIDER_FAR_ACT 0x04
#define RIDER_HEIGHT 0x06

enum RiderState { RIDER_LOAD, RIDER_WATCH, RIDER_RIDE, RIDER_CHOOSE, RIDER_LEAP, RIDER_AIR };

/*
 * @routine 0EBE:0C3 ChooseByDistance0EBE
 * @routine 0EBE:0D8 ChooseByDistanceAndFacing0EBE
 * WHAT IT DOES: Its hop by the low three bits of the player's distance sum (the carry in clear): the first by 0 and 1 3, 2 2, 3 1,
 * else 0; the second by 0 3, 1 2, 2 0, else 1 when it faces as he does and 0 when not.
 */
static uint8_t choose_by_distance(unsigned slot)
{
    uint8_t pick = (uint8_t)(object_player_distance_sum(slot) & 0x07u);

    if (pick < 0x02)
        return 0x03;
    if (pick == 0x02)
        return 0x02;
    if (pick == 0x03)
        return 0x01;
    return 0;
}

static uint8_t choose_by_distance_and_facing(unsigned slot)
{
    uint8_t pick = (uint8_t)(object_player_distance_sum(slot) & 0x07u);

    if (pick == 0)
        return 0x03;
    if (pick == 0x01)
        return 0x02;
    if (pick != 0x02 && (g.objects[slot].facing_left ^ g.objects[PLAYER_SLOT].facing_left) == 0)
        return 0x01;
    return 0;
}

/*
 * @routine 0EBE:087 ChooseActByDistance0EBE
 * WHAT IT DOES: A weak hit (1 to 4) hops 2. Else the act its distance along X in sixteenths names: 0 and 1 choose by the player's
 * distance sum, 2 hops 4 (the store at $C901).
 */
static uint8_t choose_act(unsigned slot)
{
    uint8_t hit = g.objects[slot].hit_taken;

    if (hit != 0 && hit < 0x05)
        return RIDER_WEAK_ACT;
    uint8_t act = stage9_rider_act(object_distance_x(slot).distance >> 4);

    switch (act) {
    case 0: return choose_by_distance(slot);
    case 1: return choose_by_distance_and_facing(slot);
    case 2: return RIDER_FAR_ACT;      /* the table at $C8BD names $C901 for act 2 */
    default: stage9_past_the_table("choose_act", act, 3); return 0;   /* the table at $C8BD has 3 entries */
    }
}

/*
 * @routine 0EBD:7F7 JumpByStateTable0EBD7F7 (the table at $C809: states 0 to 5)
 * @routine 0EBE:015 LoadAttrByArg0EBE
 * @routine 0EBE:026 ListFaceThenNear0EBE
 * @routine 0EBE:04B RideSourceOrState5_0EBE
 * @routine 0EBE:075 FaceThenChoose0EBE
 * @routine 0EBE:107 SpeedByFacingAndStep0EBE
 * @routine 0EBE:15E FrameByRiseThenLand0EBE
 * WHAT IT DOES: Kind $2D. State 0: its record, attribute $8C; with a walker (its start argument) it rides (state 2), else it watches
 * (1). 1: its list facing the player; within $60 across, state 3. 2: 20 below its walker while that one is a walker; else stopped,
 * state 5. 3: facing him, its hop chosen. 4: its hop's speeds by its facing. 5: rising or falling frame; landed, state 3.
 * WAITS: no.
 */
void stage9_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Rider *r = OBJECT_OWN(Stage9Rider, o);
    unsigned source;

    switch (o->state) {
    case RIDER_LOAD:
        (void)object_load_record(slot);
        o->sprite_attr = RIDER_ATTR;
        if (o->start_arg != 0)
            o->state++;
        break;
    case RIDER_WATCH:
        (void)object_play_list(slot, stage9_rider_watch_list());
        o->facing_left = object_left_of_player(slot);
        if (object_distance_x(slot).distance >= RIDER_NEAR)
            break;
        o->state = RIDER_CHOOSE;
        break;
    case RIDER_RIDE:
        source = o->start_arg;
        if (source != 0 && g.objects[source].kind == WALKER_KIND) {
            object_copy_place(source, slot);
            o->vy = RIDER_BELOW_SPEED;
            object_apply_velocity_y(slot);
            break;
        }
        o->vx = 0;
        o->vy = 0;
        o->state = RIDER_AIR;
        break;
    case RIDER_CHOOSE:
        o->facing_left = object_left_of_player(slot);
        r->act = 0;
        r->act = choose_act(slot);
        o->state++;
        break;
    case RIDER_LEAP:
        o->vx = stage9_rider_vx(o->facing_left, r->act);
        o->vy = stage9_rider_vy(o->facing_left, r->act);
        o->state++;
        break;
    case RIDER_AIR:
        o->frame = stage9_rider_frame(o->vy < 0);
        if ((object_stop_on_landing(slot, RIDER_HEIGHT, true, false) & 0x01u) == 0)
            break;
        o->state = RIDER_CHOOSE;
        o->substate = 0;
        break;
    default:                            /* the table at $C809 has 6 entries */
        stage9_past_the_table("stage9_kind_2d", o->state, 6);
        break;
    }
}
