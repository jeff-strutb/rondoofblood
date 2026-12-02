/*
 * stage2_b_raft.c: stage 2's kind $2B, the raft on the water (the record's RaftOnWater, 051D:66E, and the routines it calls to
 * swing, carry the player, sink when stepped on and break into six pieces).
 */
#include "audio/audio.h"
#include "data/stage2_b_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage2_b.h"

#define SLOT_FIRST_FREE 0x30u
#define SLOT_END_FREE 0x40u
#define RAFT_WIDTH 0x20u                /* the box the player stands on: its half width and half height */
#define RAFT_HEIGHT 0x10u
#define RAFT_BREAKS_AT 4u               /* the throws it takes before it breaks */
#define BOB_END 0x10u
#define KIND_PIECE_THROWN 0x4Cu
#define KIND_PIECE_RAFT 0x4Du
#define FIRST_RAFT_PIECE 0x10u
#define END_RAFT_PIECE 0x16u

/* @routine 051D:7B9 SetKindAndPlaceOfY051B: gives slot `to` the kind and this object's Y low and X. */
static void set_kind_and_place(const Object *o, unsigned to, uint8_t kind)
{
    Object *p = &g.objects[to];

    p->kind = kind;
    p->y_lo = o->y_lo;
    p->x_lo = o->x_lo;
    p->x_hi = o->x_hi;
}

/*
 * @routine 051D:6DE SwingAndDrift051B
 * WHAT IT DOES: The X speed from the cosine of a 16-bit angle (work_e high, work_d low) times $B0; the angle goes on by $0180; every
 * full turn corrects X by how far it has drifted from the kept map X (work_g and work_f).
 * WAITS: no.
 */
static void swing_and_drift(Object *o)
{
    uint32_t product = scale_by_cosine(o->work_e, 0xB0u);
    unsigned low = (unsigned)o->work_d + 0x80u;
    unsigned high = (unsigned)o->work_e + 1u + (low > 0xFFu ? 1u : 0u);
    unsigned sum;
    uint8_t back, difference;
    unsigned carry;

    o->vx_hi = (uint8_t)(product >> 16);
    o->vx_lo = (uint8_t)(product >> 8);
    o->work_d = (uint8_t)low;
    o->work_e = (uint8_t)high;
    if (high <= 0xFFu)
        return;
    o->work_d = 0;
    o->work_e = 0;
    o->x_frac = 0;
    sum = (unsigned)(uint8_t)(g.scroll_x_lo[0] + o->x_lo);
    back = o->work_g;
    carry = sum >= back ? 1u : 0u;
    difference = (uint8_t)(sum - back);
    o->vx_hi = (uint8_t)(0u - difference);
    o->vx_lo = 0;
}

/*
 * @routine 051D:736 CarryTouchingPlayer051B
 * WHAT IT DOES: With the player touching (box $20 by $10): marks it in work_i (and work_l when a column of his terrain read
 * something) and, the player standing still, pushes him by the object's X speed (push bit 4) and sets loop flag bit 0; else clears
 * that bit.
 * WAITS: no.
 */
static void carry_touching_player(unsigned slot, Object *o)
{
    const Object *player = &g.objects[0];

    o->work_i = 0;
    if (!object_contact_with_player(slot, RAFT_WIDTH, RAFT_HEIGHT)) {
        o->loop_flags &= 0xFE;
        return;
    }
    if ((g.column_hit[0] | g.column_hit[1] | g.column_hit[2]) != 0)
        o->work_l = 1;
    o->work_i = 1;
    if ((player->vx_lo | player->vx_hi) != 0) {
        o->loop_flags &= 0xFE;
        return;
    }
    g.player_push |= 0x10;
    g.push_x = (uint16_t)(o->vx_lo | o->vx_hi << 8);
    o->loop_flags |= 0x01;
}

/*
 * @routine 051D:7CF BreakRaftIntoSix051B
 * WHAT IT DOES: Clears slots $10 to $15 and starts a kind $4D piece in each at this place, sound $19, and clears this object.
 * WAITS: no.
 */
static void break_raft(unsigned slot, Object *o)
{
    for (unsigned piece = FIRST_RAFT_PIECE; piece < END_RAFT_PIECE; piece++) {
        object_clear(piece);
        set_kind_and_place(o, piece, KIND_PIECE_RAFT);
    }
    sound_play(0x19);
    object_clear(slot);
}

/*
 * @routine 051D:781 SinkAndThrowOnTouch051B
 * @routine 051D:7B7 StartPiece4CBeside051B
 * WHAT IT DOES: On a new touch (work_k), starts a bob (work_j) and, a free slot found, starts a kind $4C piece beside it, counting
 * the throws up to four in work_m; while bobbing it takes its Y from a table by the bob step.
 * WAITS: no.
 */
static void sink_and_throw_on_touch(unsigned slot, Object *o)
{
    int to;

    if (o->work_j != 0) {
        if (o->work_j == BOB_END) {
            o->work_j = 0;
            return;
        }
        o->y_lo = stage2_b_bytes(S2B_RAFT_BOB)[o->work_j];
        o->work_j++;
        return;
    }
    if (o->work_k == 0)
        return;
    o->work_j++;
    o->anim_step = 0x01;
    o->work_m++;
    to = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    if (to < 0) {
        o->work_m--;
        return;
    }
    set_kind_and_place(o, (unsigned)to, KIND_PIECE_THROWN);
    (void)slot;
}

/*
 * @routine 051D:66E RaftOnWater051B
 * WHAT IT DOES: A floating platform. State 0 loads the record as sprite set 6, frame 1 and keeps its map X (work_g, work_f). After:
 * steps its list once started; at four throws it breaks up; else it swings, moves sideways unless it holds the player while the
 * screen scrolls, checks for the player and sinks on a new touch.
 * WAITS: no.
 */
void stage2_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        unsigned low = (unsigned)g.scroll_x_lo[0] + o->x_lo;

        object_load_record(slot);
        o->sprite_set = 6;
        o->frame = 1;
        o->work_g = (uint8_t)low;
        o->work_f = (uint8_t)(g.x_hi_screen[0] + o->x_hi + (low > 0xFFu ? 1u : 0u));
        return;
    }
    if (o->anim_step != 0)
        object_step_frames(slot, stage2_b_bytes(S2B_LIST_RAFT));
    if (o->work_m >= RAFT_BREAKS_AT) {
        break_raft(slot, o);
        return;
    }
    swing_and_drift(o);
    if ((o->loop_flags & 0x01u) == 0 || (g.step_x_lo[0] | g.step_x_hi[0]) == 0)
        object_apply_velocity_x(slot);
    o->work_k = 0;
    o->work_l = o->work_i;
    carry_touching_player(slot, o);
    o->work_k = (uint8_t)((o->work_l ^ o->work_i) & o->work_i);
    sink_and_throw_on_touch(slot, o);
}
