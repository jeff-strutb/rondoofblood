/*
 * stage9_chain.c: stage 9's chain (kind $35, the objects' overlay at sector 0EB9), which hangs 18 pixels above the object in the slot
 * before it, sets kind $36 in the slot after it, swings and hops, and shatters into kind $37's shards; written from the reference C
 * (src/rondo: hit_checks_b2.c, calls_b46.c, calls_b49.c, calls_b25.c, calls_b43.c, leaf_b.c, leaf_b3.c, calls_b16.c).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage9_tables.h"
#include "math/math.h"
#include "object/stage9.h"
#include "system/pad.h"
#include <stdio.h>
#include <stdlib.h>

/* A state, substate or kind the routine has no case for stops the run with a message (it is not handled silently). */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u is past the last handled one (%u)\n", routine, what, value, limit);
    exit(1);
}

typedef OBJECT_OWN_VIEW {
    uint16_t anchor_y;                  /* 18 pixels above the slot before's Y */
    uint16_t anchor_x;                  /* the slot before's X */
    int32_t offset_y : 24;              /* its Y from the anchor, while it falls, signed 16.8 */
    int32_t offset_x : 24;              /* its X from the anchor, as it swings, signed 16.8 */
    uint8_t wait;                       /* frames before it sets off */
} Stage9Chain;
OBJECT_OWN_FITS(Stage9Chain);

#define CHAIN_FOLLOWER 0x36             /* the kind it sets in the slot after it */
#define CHAIN_WAIT 0x10
#define CHAIN_ABOVE 18u                 /* pixels up */
#define CHAIN_FALL_FRAME 0x0F
#define CHAIN_FALL_SPEED_HIGH 0x04      /* its Y speed's high byte when the slot before is empty */
#define CHAIN_SWING_MOST 0x18           /* the bounds of its X offset, in pixels */
#define CHAIN_SWING_LEAST (-0x12)
#define CHAIN_SWING_TURN (-2)           /* at this offset it may end its swing, one time in two */
#define CHAIN_SET_OFF 0x0080            /* its X speed as it sets off */
#define CHAIN_HOP_VY (-0x0480)
#define CHAIN_HOP_VX (-0x0080)
#define PAD_HOP 0x02u                   /* button 2 */
#define SHARD_KIND 0x37
#define SHARDS 11u
#define SHARD_FIRST 0x15u               /* the slots its shards are put in: the first empty from $15 to $1F */
#define SHARD_END 0x20u
#define SHATTER_LEFT 0x9C               /* the kind it becomes */
#define SHATTER_WAIT 0x30               /* the bell's barrel hold after the shatter */
#define DEBRIS_KIND 0x9B
#define HIT_DEAD 0x80u                  /* hit_status bit 7 */

enum ChainState { CHAIN_START, CHAIN_HANG, CHAIN_FALL, CHAIN_SWING, CHAIN_END, CHAIN_IDLE, CHAIN_SHATTER };

static Stage9Chain *chain_of(Object *o)
{
    return OBJECT_OWN(Stage9Chain, o);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 0EBC:673 NotePlaceAbovePrevious0EBC
 * WHAT IT DOES: Its anchor: 18 pixels above the slot before's Y, at its X. Returns the pixel the original's carry out of that add
 * (the slot before at Y 18 or more) leaves for @routine 0EBC:691 PlaceByOffsets0EBC, which adds the carry into the Y.
 */
static unsigned note_place_above_previous(unsigned slot)
{
    Stage9Chain *c = chain_of(&g.objects[slot]);
    const Object *before = &g.objects[slot - 1u];

    c->anchor_y = (uint16_t)(object_px_y(before) - CHAIN_ABOVE);
    c->anchor_x = object_px_x(before);
    return object_px_y(before) >= CHAIN_ABOVE ? 1u : 0u;
}

/*
 * @routine 0EBC:691 PlaceByOffsets0EBC
 * WHAT IT DOES: Its place: the anchor plus its offsets, `extra` more pixels along Y (the carry the original adds into the Y low).
 */
static void place_by_offsets(unsigned slot, unsigned extra)
{
    Object *o = &g.objects[slot];
    const Stage9Chain *c = chain_of(o);

    object_set_px_y(o, (uint16_t)(c->anchor_y + (uint16_t)(c->offset_y >> 8) + extra));
    object_set_px_x(o, (uint16_t)(c->anchor_x + (uint16_t)(c->offset_x >> 8)));
}

static void note_and_place(unsigned slot)
{
    place_by_offsets(slot, note_place_above_previous(slot));
}

/*
 * @routine 0EBC:6B7 SumXVelocity0EBC
 * WHAT IT DOES: Adds its X speed into its X offset (24 bits with the fraction), the offset's whole pixels kept from -$12 to $18.
 * Returns the extra pixel for PlaceByOffsets: 1 when the pixels before the keeping were at or past the bound on their side.
 */
static unsigned sum_x_velocity(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Chain *c = chain_of(o);
    int pixel;

    c->offset_x = (int32_t)(c->offset_x + o->vx);       /* the 16.8 offset and the speed, one add (24 bits) */
    pixel = c->offset_x >> 8;
    /* The original keeps the offset's middle byte between $EE and $18 by the byte's sign and replaces only that byte. The offset
       starts 0 and moves by the speed (+$0080 set off, -$0080 hop) a frame and is kept to -$12 .. $18 whole pixels, so it stays in
       -$13 .. $19 and its byte above the middle is its sign: the bytes' tests are tests of the signed pixel count, and the keeping
       moves the whole offset by the pixels past the bound (its fraction kept). */
    if (pixel >= 0) {
        if (pixel >= CHAIN_SWING_MOST)
            c->offset_x -= (pixel - CHAIN_SWING_MOST) * 256;
        return pixel >= CHAIN_SWING_MOST ? 1u : 0u;
    }
    if (pixel < CHAIN_SWING_LEAST)
        c->offset_x += (CHAIN_SWING_LEAST - pixel) * 256;
    return pixel >= CHAIN_SWING_LEAST ? 1u : 0u;
}

/* Its hanging list and its wait (@routine 0EBC:64F StartChainAfter0EBC from +$13). */
static void hang_list_then_wait(unsigned slot)
{
    (void)object_play_list(slot, stage9_chain_hang_list());
    chain_of(&g.objects[slot])->wait = CHAIN_WAIT;
}

/* State 3, setting off to the right (@routine 0EBC:6F6 ChainWait0EBC from +$22). */
static void set_off(Object *o)
{
    o->state = CHAIN_SWING;
    o->vx = CHAIN_SET_OFF;
    restart_animation(o);
}

/*
 * @routine 0EBC:7E5 ChainHop0EBC
 * WHAT IT DOES: State 2, hopping up and back to the left.
 */
static void hop(Object *o)
{
    o->state = CHAIN_FALL;
    o->vy = CHAIN_HOP_VY;
    o->vx = CHAIN_HOP_VX;
}

/*
 * @routine 0EBC:64F StartChainAfter0EBC
 * WHAT IT DOES: Its record; the slot after it cleared and made kind $36; its place; its hanging list and its wait.
 */
static void chain_start(unsigned slot)
{
    (void)object_load_record(slot);
    object_clear(slot + 1u);
    g.objects[slot + 1u].kind = CHAIN_FOLLOWER;
    note_and_place(slot);
    hang_list_then_wait(slot);
}

/*
 * @routine 0EBC:6F6 ChainWait0EBC
 * WHAT IT DOES: Its place and its hanging list; on the first screen across from X $20, it counts its wait and at 0 sets off.
 */
static void chain_hang(unsigned slot)
{
    Object *o = &g.objects[slot];

    note_and_place(slot);
    (void)object_play_list(slot, stage9_chain_hang_list());
    if (object_x_screen(o) != 0)
        return;
    if (object_px_x_in_screen(o) < 0x20)
        return;
    if (--chain_of(o)->wait == 0)
        set_off(o);
}

/* Applies gravity; returns the extra pixel the original's C left by @routine 0047:3ED ApplyGravity gives PlaceByOffsets: 1 at the
   speed limit, else when the add into the speed's low byte carried. */
static unsigned gravity_with_leftover(unsigned slot)
{
    int16_t speed = g.objects[slot].vy;
    bool at_limit = step_whole(speed) >= 7;                                    /* a falling speed of 7 a frame or more gains nothing, and leaves the carry set */
    bool carried = (unsigned)step_fraction(speed) + 0x38u > 0xFFu;             /* gravity's add into the speed's fraction carries */
    bool leftover = at_limit || carried;

    object_apply_gravity(slot);
    return leftover ? 1u : 0u;
}

/*
 * @routine 0EBC:72E ChainFall0EBC
 * WHAT IT DOES: Its anchor; frame $0F; its Y speed added into its Y offset and gravity; back at its anchor (falling, the offset's low
 * byte not negative) the Y offset is 0, it is placed and goes back to state 1 with its hanging list; else it swings across and is
 * placed.
 */
static void chain_fall(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Chain *c = chain_of(o);
    unsigned extra;

    (void)note_place_above_previous(slot);
    o->frame = CHAIN_FALL_FRAME;
    c->offset_y = (int32_t)(c->offset_y + o->vy);                /* the 16.8 offset and the speed, one add (24 bits) */
    extra = gravity_with_leftover(slot);
    /* The original tests bit 7 of the offset's pixel low byte. The offset starts 0 and is moved by the hop's speed (-$0480) against
       gravity ($38 a frame), so it is never below about -47 pixels: that bit is its sign. */
    if (o->vy >= 0 && c->offset_y >= 0) {
        c->offset_y = 0;
        place_by_offsets(slot, extra);
        o->state = CHAIN_HANG;
        restart_animation(o);
        hang_list_then_wait(slot);
        return;
    }
    place_by_offsets(slot, sum_x_velocity(slot));
}

/*
 * @routine 0EBC:787 ChainSwing0EBC
 * WHAT IT DOES: Button 2 makes it hop. Else it swings along its X speed with its swinging list, until its X offset's low byte is $18,
 * or $FE one time in two at random; then state 4.
 */
static void chain_swing(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Stage9Chain *c = chain_of(o);

    if ((pad_pressed(0) & PAD_HOP) != 0) {
        hop(o);
        return;
    }
    if ((c->offset_x >> 8) != CHAIN_SWING_MOST) {
        uint8_t chance = (uint8_t)(next_random(&g.random) & 0x01u);

        if (chance != 0 || (c->offset_x >> 8) != CHAIN_SWING_TURN) {
            (void)sum_x_velocity(slot);
            note_and_place(slot);
            (void)object_play_list(slot, stage9_chain_swing_list());
            return;
        }
    }
    restart_animation(o);
    o->state = CHAIN_END;
}

/*
 * @routine 0EBC:7C6 ChainEnd0EBC
 * WHAT IT DOES: Its place and its end list; at the list's end it sets off again with its X offset negative, else it hops.
 */
static void chain_end(unsigned slot)
{
    Object *o = &g.objects[slot];

    note_and_place(slot);
    if (object_play_list(slot, stage9_chain_end_list()) != FRAME_LIST_ENDED)
        return;
    if (chain_of(o)->offset_x < 0) {
        set_off(o);
        return;
    }
    hop(o);
}

/* @routine 0EBD:0A7 ClearFirstEmptySlot0EBD: the first empty slot from $15 to $1F, cleared; -1 with none. */
static int clear_first_empty(void)
{
    for (unsigned at = SHARD_FIRST; at < SHARD_END; at++) {
        if (g.objects[at].kind == 0) {
            object_clear(at);
            return (int)at;
        }
    }
    return -1;
}

typedef OBJECT_OWN_VIEW {
    uint8_t choice;                     /* its frame by stage9_shard_frame */
    uint8_t life;                       /* its frames before it becomes debris */
} Stage9ShardOwn;
OBJECT_OWN_FITS(Stage9ShardOwn);

/*
 * @routine 0EBD:000 ShatterEleven0EBD
 * WHAT IT DOES: Clears the slots after and before it; puts up to 11 shards (kind $37, its facing, each its choice, frames and speeds)
 * in the first empty slots from $15; marks slot $11 $30; and becomes kind $9C from state 0.
 */
static void chain_shatter(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_clear(slot + 1u);
    object_clear(slot - 1u);
    for (unsigned piece = 0; piece < SHARDS; piece++) {
        int to = clear_first_empty();
        Object *s;
        Stage9Shard shard;

        if (to < 0)
            break;
        object_start_at_place(SHARD_KIND, slot, (unsigned)to);
        s = &g.objects[to];
        s->facing_left = o->facing_left;
        shard = stage9_shard(piece);
        OBJECT_OWN(Stage9ShardOwn, s)->choice = shard.choice;
        OBJECT_OWN(Stage9ShardOwn, s)->life = shard.life;
        s->vx = shard.vx;
        s->vy = shard.vy;
    }
    stage9_bell()->barrel_hold = SHATTER_WAIT;
    o->kind = SHATTER_LEFT;
    o->state = 0;
}

/*
 * @routine 0EBC:61F FallWithoutPrevious0EBC
 * WHAT IT DOES: Kind $35. With the slot before it empty it falls at 4 pixels a frame (its Y speed's high byte). Else, once hit to
 * death or off the screen's height, state 6 (@routine 0EBC:5FF ToState6WhenHitOrAway0EBC); then its state's handler (the table at
 * $BE41; state 5 does nothing).
 * WAITS: no.
 */
void stage9_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[slot - 1u].kind == 0) {
        object_set_vy_whole(o, CHAIN_FALL_SPEED_HIGH);   /* kept, live: the chain may fall (gravity ran, Y fraction nonzero) before its slot-before empties */
        object_apply_velocity_y(slot);
        return;
    }
    if ((o->hit_status & HIT_DEAD) != 0) {
        o->state = CHAIN_SHATTER;
    } else {
        int8_t high = (int8_t)object_y_screen(o);
        uint8_t low = object_px_y_in_screen(o);

        /* off the screen's height: a Y screen above the first with the Y low from $80, or below it with the Y low under $80 */
        if (high > 0 ? low >= 0x80u : (high < 0 && low < 0x80u))
            o->state = CHAIN_SHATTER;
    }
    switch (o->state) {
    case CHAIN_START: chain_start(slot); break;
    case CHAIN_HANG: chain_hang(slot); break;
    case CHAIN_FALL: chain_fall(slot); break;
    case CHAIN_SWING: chain_swing(slot); break;
    case CHAIN_END: chain_end(slot); break;
    case CHAIN_IDLE: break;
    case CHAIN_SHATTER: chain_shatter(slot); break;
    default: stop_unhandled("stage9_kind_35", "state", o->state, CHAIN_SHATTER); break;
    }
}

/*
 * @routine 0EBD:0BA StateThenFrameByWork0EBD
 * WHAT IT DOES: Kind $37, a shard. Its record, its frame by its choice (@routine 0EBD:0BD FrameByWorkOrRun0EBD), staying put in the
 * scroll (loop flags bit 0, @routine 0EBC:183 LoopFlagBit00EBC_183); then for its frames gravity without a limit and its speeds
 * (@routine 0EBD:0D9 CountThenKind9B_0EBD), and it becomes kind $9B from state 0.
 * WAITS: no.
 */
void stage9_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9ShardOwn *s = OBJECT_OWN(Stage9ShardOwn, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = stage9_shard_frame(s->choice);
        o->loop_flags |= 0x01u;
        return;
    }
    if (--s->life == 0) {
        o->kind = DEBRIS_KIND;
        o->state = 0;
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}
