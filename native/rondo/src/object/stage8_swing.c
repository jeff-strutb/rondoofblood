/*
 * stage8_swing.c: stage 8's swinging chains (kinds $2B, $2C and $3A, one handler; the record's stage08_calls_c.c, leaf_c.c and
 * stage_unreached_c.c, sector 0D5C). An anchor builds a chain of links (kind $BA, which is $3A's handler) in the slots after it, each
 * hanging from the one before; each link swings at its own angle from its place under the one before, counting its angle up and
 * down between its limits, or, struck, turning the other way. The end of the short chain carries the player.
 */
#include <stdbool.h>
#include <stdint.h>

#include "object/stage8.h"
#include "player/player.h"

/* A link's own state (the anchor's too, which uses only its role). Only this file reads it, so its fields need not stand at the
   original's places; none is at the hit tests' places. */
typedef OBJECT_OWN_VIEW {
    uint8_t role;                       /* 0 the anchor; 1 a link; 2 the end of the short chain; 3 the end of the long one */
    uint8_t from;                       /* the slot it hangs from */
    uint8_t length;                     /* its length from the one before, growing to $0F */
    uint16_t angle;                     /* its angle, 8.8: the whole part is the heading it hangs at */
} SwingLink;
OBJECT_OWN_FITS(SwingLink);

static SwingLink *link_of(Object *o) { return OBJECT_OWN(SwingLink, o); }

/* Its heading, the whole part of its angle; and its angle turned by whole steps, the fraction kept. */
static uint8_t heading(const SwingLink *l) { return (uint8_t)(l->angle >> 8); }
static void turn(SwingLink *l, int steps) { l->angle = (uint16_t)(l->angle + steps * 0x100); }

enum { ROLE_ANCHOR, ROLE_LINK, ROLE_SHORT_END, ROLE_LONG_END };

#define KIND_LINK 0xBA
#define KIND_LONG_END 0xAC
#define SPRITE_SET_STAGE 6
#define ANCHOR_FRAME 0x5D
#define LONG_END_FRAME 0x5C
#define SHORT_END_FRAME 0x5F
#define LINK_FRAME 0x60
#define SHORT_LINKS 5
#define SHORT_ANGLE 0x0E
#define LONG_ANGLE_FROM_REST 0x72       /* the long chain's angle under an anchor with start argument 0 */
#define LONG_ANGLE 0xE0
#define LONG_LINKS 6
#define LONG_LINKS_NEGATIVE 7           /* under an anchor with a negative start argument */
#define CLEARED_TO_SLOT 0x2C            /* the slots after the chain up to this one go */
#define LAST_SLOT_KEEPS_FRAME 0x23
#define FAST_SLOT 0x24                  /* links from this slot count their angle by 2 */
#define LONGEST 0x0F
#define TURN_STEP 0x0180u
#define STRUCK_INVULN 0x10
#define CARRY_WIDTH 0x18
#define CARRY_HEIGHT 0x1E
#define PUSH_RIDING 0x10u               /* g.player_push: carried by what he stands on */

enum {
    STATE_START, STATE_UP_TO_0E, STATE_DOWN_TO_72, STATE_UP, STATE_DOWN, STATE_TURN_UP, STATE_TURN_DOWN
};

/*
 * @routine 0D5C:577 SetFrame60_0D5C
 * @routine 0D5C:580 State3UnlessEnd0D5C
 * @routine 0D5C:58F SetStateFromA0D5C
 * @routine 0D5C:565 StateByStartArg0D5C
 * WHAT IT DOES: Its state by its start argument: positive, frame $60 (not the long chain's end, nor in slot $23) and state 3;
 * negative, state 5; 0, frame $60 unless it is the long chain's end.
 */
static void state_by_start_arg(unsigned slot, Object *o)
{
    if (o->start_arg != 0 && (o->start_arg & 0x80u) == 0) {
        if (link_of(o)->role != ROLE_LONG_END && slot != LAST_SLOT_KEEPS_FRAME) {
            o->frame = LINK_FRAME;
            o->touch_hit = 0;
        }
        o->state = STATE_UP;
        return;
    }
    if (o->start_arg != 0) {
        o->state = STATE_TURN_UP;
        return;
    }
    if (link_of(o)->role == ROLE_LONG_END)
        return;
    o->frame = LINK_FRAME;
    o->touch_hit = 0;
}

/* Starts a link of the chain in slot `link` at the anchor's place, hanging from the slot before. */
static Object *start_link(unsigned anchor, unsigned link, uint8_t role, uint8_t angle)
{
    Object *o = &g.objects[link];
    SwingLink *l = link_of(o);

    object_clear(link);
    object_start_at_place(KIND_LINK, anchor, link);
    l->role = role;
    l->angle = (uint16_t)(angle << 8);
    l->from = (uint8_t)(link - 1u);
    return o;
}

/*
 * @routine 0D5C:5B3 BuildChainOfKindBA0D5C
 * @routine 0D5C:593 BecomeKindACFrame5C0D5C
 * @routine 0D5C:5A2 StartFrame5F0D5C
 * @routine 0D5C:562 StartThenStateByArg0D5C
 * WHAT IT DOES: Starts by its role. The long chain's end becomes kind $AC with frame $5C and takes its state by its start argument;
 * the short chain's end shows frame $5F with sprite set 6; a link takes its state by its start argument. The anchor shows frame $5D
 * and builds its chain in the slots after it: with start argument 0 first a short chain of five links at angle $0E, its last the
 * short end; then a long chain of six links (seven for a negative argument) that take its start argument and the angle $E0 ($72
 * for 0), its last the long end and its first hanging from the anchor; then clears the slots after it up to $2C.
 */
static void start(unsigned slot, Object *o)
{
    uint8_t link = (uint8_t)(slot + 1u);
    unsigned count;

    switch (link_of(o)->role) {
    case ROLE_LONG_END:
        o->kind = KIND_LONG_END;
        (void)object_load_record(slot);
        o->frame = LONG_END_FRAME;
        state_by_start_arg(slot, o);
        return;
    case ROLE_SHORT_END:
        (void)object_load_record(slot);
        o->touch_hit = 0;
        o->sprite_set = SPRITE_SET_STAGE;
        o->frame = SHORT_END_FRAME;
        return;
    case ROLE_LINK:
        (void)object_load_record(slot);
        state_by_start_arg(slot, o);
        return;
    default:                            /* every other role builds the chain: BuildChainOfKindBA0D5C stage08_calls_c.c:1706-1721 */
        break;
    }
    (void)object_load_record(slot);
    o->frame = ANCHOR_FRAME;
    if (o->start_arg == 0) {
        for (unsigned n = 0; n < SHORT_LINKS; n++, link++)
            (void)start_link(slot, link, ROLE_LINK, SHORT_ANGLE);
        link_of(&g.objects[link - 1u])->role = ROLE_SHORT_END;
        count = LONG_LINKS;
    } else {
        count = (o->start_arg & 0x80u) ? LONG_LINKS_NEGATIVE : LONG_LINKS;
    }
    for (unsigned n = 0; n < count; n++, link++) {
        Object *l = start_link(slot, link, ROLE_LINK, o->start_arg == 0 ? LONG_ANGLE_FROM_REST : LONG_ANGLE);

        l->start_arg = o->start_arg;
    }
    link_of(&g.objects[link - 1u])->role = ROLE_LONG_END;
    link_of(&g.objects[(uint8_t)(link - count)])->from = (uint8_t)slot;
    for (; link != CLEARED_TO_SLOT; link++) {
        if (link >= OBJECT_SLOTS)
            stage8_stop("kind $2B (BuildChainOfKindBA0D5C)", "slot cleared", link, OBJECT_SLOTS);   /* the stream's anchors are in slot $20: the loop ends at $2C */
        object_clear(link);
    }
}

/*
 * @routine 0D5C:6CF SwingAtAngle0D5C
 * WHAT IT DOES: Unless it is the anchor: grows a step longer, to $0F; hangs from the place of the one before by its length (before
 * the step) times 256 at its angle (with start argument 0, the X part cut to three quarters); and keeps the move from its last
 * place as its speed. The short chain's end, when the player stands in a box $18 by $1E on it, carries him by its X speed.
 */
static void swing(unsigned slot, Object *o)
{
    SwingLink *l = link_of(o);
    uint8_t length;
    uint32_t was_x, was_y;

    if (l->role == ROLE_ANCHOR)
        return;
    length = l->length;
    if (length != LONGEST)
        l->length++;
    object_set_velocity_from_angle(o, heading(l), (uint16_t)(length << 8));
    if (o->start_arg == 0) {
        int16_t half = (int16_t)(o->vx >> 1);

        o->vx = (int16_t)((half >> 1) + half);
    }
    was_x = o->x;
    was_y = o->y;
    if (l->from >= OBJECT_SLOTS)
        stage8_stop("kind $3A (SwingAtAngle0D5C)", "hung-from slot", l->from, OBJECT_SLOTS);
    object_copy_place(l->from, slot);
    object_apply_velocity(slot);
    o->vx = (int16_t)((int32_t)o->x - (int32_t)was_x);   /* the speed is the move's low 16 bits: the reference subtracts the (low pixel byte, fraction) pairs, stage_unreached_c.c:1161-1172 */
    o->vy = (int16_t)((int32_t)o->y - (int32_t)was_y);
    if (l->role == ROLE_SHORT_END && object_contact_with_player(slot, CARRY_WIDTH, CARRY_HEIGHT)) {
        g.player_push |= PUSH_RIDING;
        g.push_x = o->vx;
    }
}

/*
 * @routine 0D5C:542 ActByState0D5C_542
 * @routine 0D5C:6BF CountAngleUpTo0E_0D5C
 * @routine 0D5C:6AC CountAngleDownTo72_0D5C
 * @routine 0D5C:696 CountAngleUp0D5C
 * @routine 0D5C:682 CountAngleDown0D5C
 * @routine 0D5C:661 TurnUpUntilHit0D5C
 * @routine 0D5C:646 TurnDownUntilHit0D5C
 * @routine 0D5C:67A SetInvulnThenSwing0D5C
 * WHAT IT DOES: Kinds $2B, $2C and $3A. By state: 0 starts; then each swings after moving its angle: 1 up to $0E then on, 2 down to
 * $72 then back; 3 up (from slot $24 by 2, with no turn back) and on at 0, 4 down (from slot $24 by 2) and back at 0; 5 turns up by
 * $180 a frame and 6 down, each struck going to the other with $10 frames that it cannot be hit.
 */
void stage8_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    SwingLink *l = link_of(o);

    switch (o->state) {
    case STATE_START:
        start(slot, o);
        return;
    case STATE_UP_TO_0E:
        turn(l, 1);
        if (heading(l) == SHORT_ANGLE + 1u) {
            turn(l, -1);
            o->state++;
        }
        break;
    case STATE_DOWN_TO_72:
        turn(l, -1);
        if (heading(l) == LONG_ANGLE_FROM_REST - 1u) {
            turn(l, 1);
            o->state--;
        }
        break;
    case STATE_UP:
        turn(l, slot >= FAST_SLOT ? 2 : 1);
        if (slot < FAST_SLOT && heading(l) == 0)
            o->state++;
        break;
    case STATE_DOWN:
        turn(l, slot >= FAST_SLOT ? -2 : -1);
        if (heading(l) == 0)
            o->state--;
        break;
    case STATE_TURN_UP:
        l->angle = (uint16_t)(l->angle + TURN_STEP);
        if (o->hit_taken != 0) {
            o->state++;
            o->invuln_timer = STRUCK_INVULN;
        }
        break;
    case STATE_TURN_DOWN:
        l->angle = (uint16_t)(l->angle - TURN_STEP);
        if (o->hit_taken != 0) {
            o->state--;
            o->invuln_timer = STRUCK_INVULN;
        }
        break;
    default:
        stage8_stop("kind $2B (ActByState0D5C_542)", "state", o->state, 7);
    }
    swing(slot, o);
}
