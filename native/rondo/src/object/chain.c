/*
 * chain.c: the chain (chain.h): a head that drags nine links behind it, sways on a pattern of states, aims its links at the player
 * and lashes, and when beaten collapses, its links launched and turned into other kinds. The head leaves a trail of its angles that
 * the links follow. The record's stage07_more_c.c, stage07_calls_c.c and leaf_c.c (sectors 0BFD and 0BFE) and stage08_calls_c.c,
 * stage08_more_c.c and leaf_c.c (sectors 0D5B and 0D5C): the same code, each copy with its own tables (data/chain_tables.h) and the
 * differences its ChainLook gives.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/chain_tables.h"
#include "math/math.h"
#include "object/chain.h"
#include "object/object.h"
#include "object/object_own.h"
#include "player/player.h"

/* The head's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t angle;                     /* its angle, 8.8: the whole part is its heading's angle, which its sway moves */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t aim;                        /* the angle it lashes toward */
    uint8_t timer;                      /* the frames of a turn or a wait */
    uint8_t ease;                       /* which speed target it eases toward (the blink's mark) */
    uint16_t phase;                     /* its sway's phase: the high byte is the angle whose cosine sways it */
    uint8_t row;                        /* its sway's row */
    uint8_t step;                       /* its step in its pattern of states */
    uint8_t wait;                       /* its wait to its next state, and its collapse's frames */
} ChainHead;
OBJECT_OWN_FITS(ChainHead);

/* A link's own state: the same places as the head's for the speed, the aim, the timer and the ease. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* its heading */
    uint8_t unused;
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t aim;                        /* the angle it lashes toward */
    uint8_t timer;                      /* the frames of a turn or a wait */
    uint8_t ease;                       /* which speed target it eases toward */
    uint8_t number;                     /* 0 to 8 */
    uint8_t becomes;                    /* the kind it becomes once launched and landed */
    uint8_t flicker;                    /* its frames of flicker once landed */
} ChainLink;
OBJECT_OWN_FITS(ChainLink);

static ChainHead *head_of(Object *o) { return OBJECT_OWN(ChainHead, o); }
static ChainLink *link_of(Object *o) { return OBJECT_OWN(ChainLink, o); }

#define LINKS 9                         /* the links lie in the nine slots after the head */
#define TRAIL_BYTES 0x80
#define KIND_PIECE 0x9C
#define PIECE_FIRST_SLOT 0x30
#define PIECE_END_SLOT 0x40
#define STATE_BEATEN 4
#define SOUND_PIECE 0x15
#define DRAG_SPEED_HIGH 0xF8
#define AIM_LOW 0x50                    /* the angles from its last link to the player it lashes at */
#define AIM_HIGH 0xB0
#define AIM_ROUNDING 0xF8u
#define AIM_WAIT 0x60
#define LASH_FRAMES 0x30
#define TURN_SLOW 2
#define TURN_FAST 8
#define BLINK_MARK 2
#define HITS_THAT_HALVE 5
#define COLLAPSE_FRAMES 0x60
#define COLLAPSE_RISE (-0x400)
#define PIECE_COUNT_MASK 0x1F
#define LINK_LAST 8
#define LINK_LASH_EASE 1
#define LINK_LAND_HEIGHT 0
#define LINK_FLICKER_FRAMES 0x20
#define LINK_RISE (-4)                  /* the whole part of a link's Y speed as it takes off (0xFC as a byte) */
#define LINK_STILL_SPEED (-1)
#define PACE_KEPT 0x87u                 /* the pace without bits 3 to 6 */

/* The head's trail of its angles, newest first, which the links take theirs from (128 bytes in the overlay). One chain is in play at a time. */
static uint8_t trail[TRAIL_BYTES];

/* A place in the trail, stopped when it is past it. */
static unsigned trail_place(unsigned place)
{
    if (place >= TRAIL_BYTES) {
        fprintf(stderr, "rondo: chain follow_trail: trail place %u is past the trail (%u bytes)\n", place, TRAIL_BYTES);
        exit(1);
    }
    return place;
}

/* The whole part of an 8.8 value, and an 8.8 value of a whole part with no fraction. */
static uint8_t whole(uint16_t value)
{
    return (uint8_t)(value >> 8);
}

static uint16_t from_whole(uint8_t part)
{
    return (uint16_t)(part << 8);
}

/* A slot of the object table, stopped when it is not one: `slot` is the head or a link of it (the head's slot plus 1 to 9). */
static unsigned checked_slot(unsigned slot, const char *routine)
{
    if (slot >= OBJECT_SLOTS) {
        fprintf(stderr, "rondo: chain %s: slot %u is past the object table (%u slots)\n", routine, slot, OBJECT_SLOTS);
        exit(1);
    }
    return slot;
}

/* A state or substate past the last the routine handles: stops the run. */
static void state_stop(const char *routine, unsigned value, unsigned last)
{
    fprintf(stderr, "rondo: chain %s: value %u is past the last handled (%u)\n", routine, value, last);
    exit(1);
}

/* The head's heading: the whole part of its angle. */
static uint8_t heading(const ChainHead *h)
{
    return whole(h->angle);
}

static void set_heading(ChainHead *h, uint8_t angle)
{
    h->angle = (uint16_t)(angle * 256u + h->angle % 256u);        /* the whole part replaced, the angle's fraction (run-time turning) kept */
}

static uint8_t angle_to_player(const Object *o)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    return angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
}

/*
 * @routine 0BFD:77B EaseWorkFToTarget0BFD
 * @routine 0D5B:527 EaseWorkFToTarget0D5B
 * WHAT IT DOES: A speed eased a step toward the target its ease picks (up or down by that ease's step), stopping on the target.
 */
static uint16_t eased(uint16_t speed, uint8_t ease, const ChainLook *look)
{
    uint16_t target = from_whole(chain_speed_target(look->tables, ease));
    uint16_t step = chain_speed_step(look->tables, ease);

    if (speed == target)
        return speed;
    if (whole(speed) < whole(target)) {
        speed = (uint16_t)(speed + step);
        return whole(speed) == whole(target) ? target : speed;
    }
    speed = (uint16_t)(speed - step);
    return speed < target ? target : speed;
}

/* ---- the head ---- */

/*
 * @routine 0BFD:5C6 StartNineLinks0BFD
 * @routine 0D5B:372 StartNineParts0D5B
 * WHAT IT DOES: Loads the record, waits $80, puts the trail at rest and starts its nine links, numbered 0 to 8, in the slots after it.
 */
static void start_links(unsigned slot, ChainHead *h, const ChainLook *look)
{
    (void)object_load_record(slot);
    h->wait = 0x80;
    for (unsigned i = 0; i < TRAIL_BYTES; i++)
        trail[i] = look->angle_offset;
    for (unsigned n = 0; n < LINKS; n++) {
        unsigned link = checked_slot(slot + 1u + n, "start_links");

        object_clear(link);
        object_start_at_place(look->link_kind, slot, link);
        link_of(&g.objects[link])->number = (uint8_t)n;
    }
}

/*
 * @routine 0BFD:6FE NextStateOnTimer0BFD
 * @routine 0D5B:4AA NextStateByPattern0D5B
 * WHAT IT DOES: Counts its wait down; when it is out, takes one of four waits at random and the next state of its sixteen-step
 * pattern.
 */
static void next_state_on_timer(Object *o, ChainHead *h, const ChainLook *look)
{
    if (h->wait != 0) {
        h->wait--;
        return;
    }
    h->wait = chain_wait(look->tables, next_random(&g.random));
    o->state = chain_next_state(look->tables, h->step);
    o->substate = 0;
    h->step++;
}

/*
 * @routine 0BFD:741 DragChainAndMove0BFD
 * @routine 0D5B:4ED MoveChainOfNine0D5B
 * WHAT IT DOES: Drags its links: each, from the last, takes the place of the one after it and moves by its own speed; then the head
 * takes its first link's place, drifts left, and moves at its heading turned by the angle at rest, at its speed.
 */
static void drag_chain_and_move(unsigned slot, Object *o, const ChainHead *h, const ChainLook *look)
{
    for (unsigned n = LINKS - 1u; n >= 1u; n--) {
        unsigned link = checked_slot(slot + n, "drag_chain_and_move");

        object_copy_place(checked_slot(link + 1u, "drag_chain_and_move"), link);
        object_apply_velocity(link);
    }
    object_copy_place(checked_slot(slot + 1u, "drag_chain_and_move"), slot);
    object_set_vx_whole(o, DRAG_SPEED_HIGH);
    object_apply_velocity_x(slot);
    object_set_velocity_from_angle(o, (uint8_t)(heading(h) + look->angle_offset), h->speed);
    object_apply_velocity(slot);
}

/*
 * @routine 0BFD:677 SwayByRowStep0BFD
 * @routine 0BFD:6D9 ScaleByLinkRow0BFD
 * @routine 0D5B:423 SwingChainThenPickRandom0D5B
 * @routine 0D5B:485 ScaleByRecordWords0D5B
 * WHAT IT DOES: Takes its next state on its timer, drags its chain and eases its speed; its angle sways by the cosine of its phase
 * scaled by its row, and its phase steps by its row; when the phase wraps it picks a row at random and starts again.
 */
static void sway(unsigned slot, Object *o, ChainHead *h, const ChainLook *look)
{
    ChainSwayRow row;
    uint16_t phase;

    next_state_on_timer(o, h, look);
    drag_chain_and_move(slot, o, h, look);
    h->speed = eased(h->speed, h->ease, look);
    row = chain_sway_row(look->tables, h->row);
    h->angle = (uint16_t)(h->angle + scale_by_cosine(whole(h->phase), row.scale));
    phase = h->phase;
    h->phase = (uint16_t)(phase + row.phase_step);
    if (h->phase >= phase)                      /* the phase did not wrap */
        return;
    h->row = next_random(&g.random) & 3u;
    h->angle = 0;
    h->phase = 0;
}

/*
 * @routine 0BFE:02D SetNineAfterToState2_0BFE
 * @routine 0BFE:124 SetNineAfterToState3_0BFE
 * @routine 0BFE:127 SetNineFromYToState3_0BFE
 * @routine 0D5B:5D9 ChainToState2_0D5B
 * @routine 0D5B:6D0 ChainToState3_0D5B
 * WHAT IT DOES: Puts the nine links in a state from its start; launched links are told to become the head's start argument's kind.
 */
static void links_to_state(unsigned slot, uint8_t state)
{
    for (unsigned n = 1; n <= LINKS; n++) {
        Object *link = &g.objects[checked_slot(slot + n, "links_to_state")];

        link->state = state;
        link->substate = 0;
        if (state == 3)
            link_of(link)->becomes = g.objects[slot].start_arg;
    }
}

/*
 * @routine 0BFE:077 AimNineLinksAtPlayer0BFE
 * @routine 0BFD:6CC AngleFromNinthToPlayer0BFD
 * @routine 0BFE:096 ClampA50ToB0_0BFE
 * @routine 0D5B:623 AimChainAtPlayer0D5B
 * @routine 0D5B:478 AngleToPlayerFromNinthSlot0D5B
 * @routine 0D5B:642 ClampAngle50ToB0_0D5B
 * WHAT IT DOES: Aims the head and its links at the angle from its last link to the player, held to $50 to $B0 and rounded down
 * to a multiple of 8.
 */
static void aim_links_at_player(unsigned slot)
{
    uint8_t angle = angle_to_player(&g.objects[checked_slot(slot + LINKS, "chain")]);

    if (angle < AIM_LOW)
        angle = AIM_LOW;
    else if (angle > AIM_HIGH)
        angle = AIM_HIGH;
    angle &= AIM_ROUNDING;
    head_of(&g.objects[slot])->aim = angle;
    for (unsigned n = 1; n <= LINKS; n++)
        link_of(&g.objects[checked_slot(slot + n, "chain")])->aim = angle;
}

/*
 * @routine 0BFD:7EE DragThenBySubstate0BFD
 * @routine 0BFE:010 AimOrBackToState1_0BFE
 * @routine 0BFE:043 TurnToZeroBy2_0BFE
 * @routine 0BFE:061 TimedAimSound0BFE
 * @routine 0BFE:0A5 TurnTowardWorkH0BFE
 * @routine 0BFE:0C5 TurnToZeroThenState1_0BFE
 * @routine 0D5B:59A MoveChainThenBySubstate0D5B
 * @routine 0D5B:5BC AimChainIfPlayerBelow0D5B
 * @routine 0D5B:5EF TurnAngleToZeroBy2_0D5B
 * @routine 0D5B:60D AimChainAfterWait0D5B
 * @routine 0D5B:651 TurnTowardWorkH0D5B
 * @routine 0D5B:671 TurnToZeroThenState1_0D5B
 * WHAT IT DOES: Lashes: drags its chain and eases its speed; when the player is below its last link (the angle $50 to $AF) its links
 * start to turn; it turns level, waits, aims its links at the player with a sound, turns toward the aim, and turns level again to
 * sway; otherwise it goes back to swaying.
 */
static void lash(unsigned slot, Object *o, ChainHead *h, const ChainLook *look)
{
    uint8_t angle;

    drag_chain_and_move(slot, o, h, look);
    h->speed = eased(h->speed, h->ease, look);
    switch (o->substate) {
    case 0:
        angle = angle_to_player(&g.objects[checked_slot(slot + LINKS, "chain")]);
        if (angle >= AIM_LOW && angle < AIM_HIGH) {
            links_to_state(slot, 2);
            h->timer = AIM_WAIT;
            o->substate++;
        } else {
            o->state = 1;
        }
        break;
    case 1:
        h->timer--;
        set_heading(h, turn_angle_toward(heading(h), 0, TURN_SLOW) & 0xFEu);
        if (heading(h) == 0)
            o->substate++;
        break;
    case 2:
        if (--h->timer != 0)
            break;
        aim_links_at_player(slot);
        sound_play(look->lash_sound);
        h->timer = LASH_FRAMES;
        o->substate++;
        break;
    case 3:
        set_heading(h, turn_angle_toward(heading(h), (uint8_t)(h->aim - look->angle_offset), TURN_FAST));
        if (--h->timer == 0)
            o->substate++;
        break;
    case 4:
        set_heading(h, turn_angle_toward(heading(h), 0, TURN_FAST));
        if (heading(h) != 0)
            break;
        o->state = 1;
        o->substate = 0;
        h->angle = 0;
        h->phase = 0;
        break;
    default: state_stop("lash", o->substate, 4); break;
    }
}

/*
 * @routine 0BFE:0EC CollapseAndClear0BFE
 * @routine 0BFE:140 PieceOnCount0BFE
 * @routine 0D5B:698 DropChainThenFall0D5B
 * @routine 0D5B:6EC SpawnKind9COnBeat0D5B
 * WHAT IT DOES: Beaten: launches its links, shows its collapsed frame, cannot be hit, and is thrown up; then falls for $60 frames
 * dropping pieces (kind $9C) on its counts, and goes.
 */
static void collapse(unsigned slot, Object *o, ChainHead *h, const ChainLook *look)
{
    if (o->substate == 0) {
        links_to_state(slot, 3);
        o->frame = look->collapsed_frame;
        h->wait = COLLAPSE_FRAMES;
        o->hitbox_on = 0;
        o->vx = 0;
        o->vy = COLLAPSE_RISE;
        o->substate++;
        return;
    }
    if (--h->wait == 0) {
        object_clear(slot);
        return;
    }
    for (unsigned index = 0; index < CHAIN_PIECE_COUNTS; index++) {
        int piece;

        if ((h->wait & PIECE_COUNT_MASK) != chain_piece_count(look->tables, index))
            continue;
        piece = object_find_free(PIECE_FIRST_SLOT, PIECE_END_SLOT);
        if (piece >= 0) {
            object_start_at_place(KIND_PIECE, slot, (unsigned)piece);
            sound_play(SOUND_PIECE);
        }
        break;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 0BFD:543 ShiftAngleTrail0BFD
 * @routine 0BFD:5AA ChainByState0BFD
 * @routine 0BFD:561 State4SoundWhenHit0BFD
 * @routine 0BFD:57D MarkPartsByBlink0BFD
 * @routine 0BFD:7DA StartKindC2ThenState1_0BFD
 * @routine 0D5B:2F4 ActAndKeepAngleHistory0D5B
 * @routine 0D5B:312 State4WhenHit0D5B
 * @routine 0D5B:329 FlashChainWhileInvuln0D5B
 * @routine 0D5B:356 ActByState0D5B_356
 * @routine 0D5B:586 StartKindA4Child0D5B
 * WHAT IT DOES: The head. Once beaten (hit status bit 7) before its collapse, sounds (where its look has one) and collapses; while
 * swaying, it and its links blink together (their ease picks the hit-flash speed) and five hits halve its wait; then its state: 0
 * starts its links, 1 sways, 2 starts its shot and sways again, 3 lashes, 4 collapses. Last, its heading turned by the angle at rest
 * goes to the front of the trail.
 */
void chain_head(unsigned slot, const ChainLook *look)
{
    Object *o = &g.objects[slot];
    ChainHead *h = head_of(o);

    if ((o->hit_status & 0x80u) && o->state < STATE_BEATEN) {
        if (look->beaten_sound != 0)
            sound_play(look->beaten_sound);
        o->state = STATE_BEATEN;
        o->substate = 0;
    }
    if (o->state == 1) {
        uint8_t mark = o->invuln_timer != 0 ? BLINK_MARK : 0;

        h->ease = mark;
        for (unsigned n = 1; n <= LINKS; n++)
            link_of(&g.objects[checked_slot(slot + n, "chain")])->ease = mark;
        if (o->hit_taken >= HITS_THAT_HALVE)
            h->wait >>= 1;
    }
    switch (o->state) {
    case 0: start_links(slot, h, look); break;
    case 1: sway(slot, o, h, look); break;
    case 2: {
        int shot = object_find_free(PIECE_FIRST_SLOT, PIECE_END_SLOT);

        if (shot >= 0) {
            object_start_at_place(look->shot_kind, slot, (unsigned)shot);
            OBJECT_OWN(ChainShot, &g.objects[shot])->owner = (uint8_t)slot;
        }
        o->state = 1;
        break;
    }
    case 3: lash(slot, o, h, look); break;
    case STATE_BEATEN: collapse(slot, o, h, look); break;
    default: state_stop("chain_head", o->state, 4); break;
    }
    for (unsigned i = TRAIL_BYTES - 1u; i != 0; i--)
        trail[i] = trail[i - 1u];
    trail[0] = (uint8_t)(heading(h) + look->angle_offset);
}

/* ---- a link ---- */

/*
 * @routine 0BFE:183 AimLinkFromBuffer0BFE
 * @routine 0D5B:738 AimPartFromBuffer0D5B
 * WHAT IT DOES: Following: unless it is the last link, takes its angle from its place in the head's trail, eases its speed and sets
 * its velocity from them.
 */
static void follow_trail(Object *o, ChainLink *l, const ChainLook *look)
{
    if (l->number == LINK_LAST)
        return;
    l->angle = trail[trail_place(chain_link_trail_place(look->tables, l->number))];
    l->speed = eased(l->speed, l->ease, look);
    object_set_velocity_from_angle(o, l->angle, l->speed);
}

/*
 * @routine 0BFE:1B9 EaseThenBySubstate0BFE
 * @routine 0BFE:1C6 AimThenBySubstate0BFE
 * @routine 0BFE:1E6 WorkIByStep0BFE
 * @routine 0BFE:1FC TurnToTargetByK0BFE
 * @routine 0BFE:229 CountThenRewind0BFE
 * @routine 0BFE:23C TurnTowardHThenState1_0BFE
 * @routine 0D5B:76E MoveThenBySubstate0D5B
 * @routine 0D5B:79B WorkIByStep0D5B
 * @routine 0D5B:7B1 TurnPartToTarget0D5B
 * @routine 0D5B:7F1 TurnToAimThenState1_0D5B
 * WHAT IT DOES: Lashing: eases its speed and sets its velocity; takes its turn's frames by its number, turns toward its number's
 * target by 2, waits $30 frames at the faster speed, then turns toward the aim by 8 and goes back to following, its ease and speed's
 * fraction cleared.
 */
static void lash_link(Object *o, ChainLink *l, const ChainLook *look)
{
    l->speed = eased(l->speed, l->ease, look);
    object_set_velocity_from_angle(o, l->angle, l->speed);
    switch (o->substate) {
    case 0:
        l->timer = chain_link_turn_frames(look->tables, l->number);
        o->substate++;
        break;
    case 1: {
        uint8_t target = chain_link_turn_target(look->tables, l->number);

        l->timer--;
        l->angle = turn_angle_toward(l->angle, target, TURN_SLOW) & 0xFEu;
        if (l->angle == target)
            o->substate++;
        break;
    }
    case 2:
        if (--l->timer == 0) {
            l->timer = LASH_FRAMES;
            l->ease = LINK_LASH_EASE;
            o->substate++;
        }
        break;
    case 3:
        l->angle = turn_angle_toward(l->angle, l->aim, TURN_FAST);
        if (--l->timer != 0)
            break;
        l->ease = 0;
        l->speed = from_whole(whole(l->speed));    /* the speed's whole part kept, its fraction (what the easing steps left, run-time) cleared */
        o->state = 1;
        o->substate = 0;
        break;
    default: state_stop("lash_link", o->substate, 3); break;
    }
}

/*
 * @routine 0BFE:264 LaunchLandBySubstate0BFE
 * @routine 0BFE:27C LaunchByStep0BFE
 * @routine 0BFE:2CD LandOrClearLow0BFE
 * @routine 0BFE:2E5 FlickerThenBecomeL0BFE
 * @routine 0D5C:019 ActBySubstate0D5C_019
 * @routine 0D5C:031 LaunchByStep0D5C
 * @routine 0D5C:082 FallToFloorOrClear0D5C
 * @routine 0D5C:09A BlinkThenRise0D5C
 * @routine 0D5C:0BC BecomeWorkLKind0D5C
 * WHAT IT DOES: Launched when the chain collapses: thrown by its number's speeds, it cannot be hit; it falls and lands (going if it
 * falls off its first screen down), flickers $20 frames, and rises 4 pixels to become the kind the head named.
 */
static void launch_and_land(unsigned slot, Object *o, ChainLink *l, const ChainLook *look)
{
    ChainLaunch launch;

    switch (o->substate) {
    case 0:
        launch = chain_link_launch(look->tables, l->number);
        o->vx = launch.vx;
        o->vy = launch.vy;
        o->hitbox_on = 0;
        o->pace &= PACE_KEPT;
        o->substate++;
        break;
    case 1:
        if (object_y_screen(o) != 0) {
            object_clear(slot);
            break;
        }
        if (object_stop_on_landing(slot, LINK_LAND_HEIGHT, true, false) & PROBE_FLOOR) {
            l->flicker = LINK_FLICKER_FRAMES;
            o->substate++;
        }
        break;
    case 2:
        if (--l->flicker != 0) {
            o->frame = chain_link_flicker_frame(look->tables, l->flicker);
            break;
        }
        object_set_vy_whole(o, LINK_RISE);
        object_apply_velocity_y(slot);
        o->vy = LINK_STILL_SPEED;
        o->kind = l->becomes;
        o->state = 0;
        break;
    default: state_stop("launch_and_land", o->substate, 2); break;
    }
}

/* ---- the shot ---- */

#define SHOT_FIRST_LINK 9
#define SHOT_FRAMES_A_LINK 8
#define SHOT_SPEED 0x03C0
#define SHOT_LOW_ANGLE 0x40             /* it fires only at angles $40 to $BF: down */
#define SHOT_HIGH_ANGLE 0xC0
#define SHOT_HITBOX 2

/* True when a position's screen byte is two screens off either way. */
static bool two_screens_off(uint8_t screen)
{
    return screen == 0x02 || screen == 0xFE;
}

/*
 * @routine 0BFE:313 ShotByState0BFE
 * @routine 0BFE:32D LoadRecordWorkF8E9_0BFE
 * @routine 0BFE:33B StepDownOwnerChain0BFE
 * @routine 0BFE:366 ShotFromOwner0BFE
 * @routine 0BFE:3F2 FlyUntilOutside0BFE
 * @routine 0D5C:0C8 ActByStateUnlessBroken0D5C
 * @routine 0D5C:0E8 BreakUnlessLeaderAlive0D5C
 * @routine 0D5C:105 StartWithCounts8And9_0D5C
 * @routine 0D5C:113 FollowYWithOffset0D5C
 * @routine 0D5C:11B FollowYAndCount0D5C
 * @routine 0D5C:131 LaunchWhenOwnerAnimEnds0D5C
 * @routine 0D5C:1BD FlyUntilFarOff0D5C
 * WHAT IT DOES: The head's shot. Stage 8's becomes a piece (kind $9C) unless its head is a living head. State 0 loads the record; 1
 * rides down its head's links from the last, 8 frames on each; 2 sits at the head's place while the head plays its firing list,
 * then fires at the player at speed $3C0 when he is below (else goes); 3 flies until two screens off; stage 8's 4 becomes the kind it
 * was told. It goes whenever its head is beaten.
 */
void chain_shot(unsigned slot, const ChainLook *look)
{
    Object *o = &g.objects[slot];
    ChainShot *s = OBJECT_OWN(ChainShot, o);
    const Object *player = &g.objects[PLAYER_SLOT];
    unsigned owner = checked_slot(s->owner, "chain_shot");
    uint8_t angle;

    if (look->head_kind != 0 && (g.objects[owner].kind != look->head_kind || g.objects[owner].state == STATE_BEATEN)) {
        o->kind = KIND_PIECE;
        o->state = 0;
        return;
    }
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        s->ticks = SHOT_FRAMES_A_LINK;
        s->link = SHOT_FIRST_LINK;
        break;
    case 1:
        if (g.objects[owner].state == STATE_BEATEN) {
            object_clear(slot);
            break;
        }
        object_copy_place(checked_slot(owner + s->link, "chain_shot"), slot);
        if (--s->ticks != 0)
            break;
        s->ticks = SHOT_FRAMES_A_LINK;
        if (--s->link == 0)
            o->state++;
        break;
    case 2:
        (void)object_play_list(slot, chain_shot_list(look->tables));
        if (g.objects[owner].state == STATE_BEATEN) {
            object_clear(slot);
            break;
        }
        object_copy_place(owner, slot);
        if (object_play_list(owner, chain_firing_list(look->tables)) != FRAME_LIST_ENDED)
            break;
        angle = angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
        if (angle < SHOT_LOW_ANGLE || angle >= SHOT_HIGH_ANGLE) {
            object_clear(slot);
            break;
        }
        object_set_velocity_from_angle(o, angle, SHOT_SPEED);
        o->hitbox_on = SHOT_HITBOX;
        o->state++;
        break;
    case 3:
        if (two_screens_off(object_x_screen(o)) || two_screens_off(object_y_screen(o))) {
            object_clear(slot);
            break;
        }
        (void)object_play_list(slot, chain_shot_list(look->tables));
        object_apply_velocity(slot);
        break;
    case 4:
        if (look->head_kind == 0)
            break;
        o->kind = s->becomes;
        o->state = 0;
        break;
    default: state_stop("chain_shot", o->state, 4); break;
    }
}

/*
 * @routine 0BFE:169 LinkByState0BFE
 * @routine 0D5B:715 ActByState0D5B_715
 * @routine 0D5B:72F StartWithHitBox82_0D5B
 * WHAT IT DOES: A link. State 0 loads the record (with the hit box its look sets, where it sets one); 1 follows the trail; 2 lashes;
 * 3 is launched.
 */
void chain_link(unsigned slot, const ChainLook *look)
{
    Object *o = &g.objects[slot];
    ChainLink *l = link_of(o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        if (look->link_hitbox != 0)
            o->hitbox_on = look->link_hitbox;
        break;
    case 1: follow_trail(o, l, look); break;
    case 2: lash_link(o, l, look); break;
    case 3: launch_and_land(slot, o, l, look); break;
    default: state_stop("chain_link", o->state, 3); break;
    }
}
