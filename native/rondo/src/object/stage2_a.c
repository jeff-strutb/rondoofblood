/*
 * stage2_a.c: stage 2's kinds of the first slice, the objects' overlay at sector 051B to 051C (the record's stage02_objects_a.c,
 * stage02_objects_b.c, enemies_l6_stage04.c, enemies_l6_tables.c and state_countdown.c): $21 the spawner, $22 the walker, $30 and
 * $31 the things that break into pieces, $32 the block that follows, $33 a falling piece and $3D a bouncing one. The kinds of
 * the later states of the slice are in stage2_a2.c. Each kind is one function the dispatch (stage2.c) calls; the state's and
 * the substate's handlers are the static functions it picks from.
 */
#include "audio/audio.h"
#include "data/stage2_a_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage2_a.h"

#define SLOT_FIRST_FREE 0x30u
#define SLOT_END_FREE 0x40u
#define SLOT_FIRST_RELEASE 0x50u
#define SLOT_END_RELEASE 0x54u
#define HIT_BREAK 5u                    /* a hit of this much or more breaks the object */

/*
 * @routine 051B:23D LoadRecordA04
 * @routine 051B:76A LoadRecordB04
 * WHAT IT DOES: Loads the object's record.
 * WAITS: no.
 */
static void load_record_only(unsigned slot)
{
    object_load_record(slot);
}

/* The two objects that break into a piece share the end: the event recorded, the next kind the start argument names, a timer
   of $10, state 0, and the piece the kind says started in a free slot from $50 to $53 at the place. Returns that slot, or -1. */
static int break_into_piece(unsigned slot, uint8_t piece_kind)
{
    Object *o = &g.objects[slot];
    int found;

    record_object_event(slot);
    o->kind = o->start_arg;
    o->invuln_timer = 0x10;
    o->state = 0;
    found = object_find_free(SLOT_FIRST_RELEASE, SLOT_END_RELEASE);
    if (found >= 0)
        object_start_at_place(piece_kind, slot, (unsigned)found);
    return found;
}

/*
 * @routine 051A:7C5 LoadThenBreakIntoThrownPiece
 * WHAT IT DOES: In state 0 loads the record and sets sprite set 7, frame 1 and half height $16. Later steps its list; once its
 * hits reach 5 it records its event, becomes the kind in its start argument (timer $10, state 0) and starts a kind $9C object
 * in a free slot from $50 at its place, thrown up ($FA00) for one move along Y.
 * WAITS: no.
 */
void stage2_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];
    int piece;

    if (o->state == 0) {
        object_load_record(slot);
        o->sprite_set = 7;
        o->frame = 1;
        o->hitbox_half_h = 0x16;
        return;
    }
    object_step_frames(slot, stage2_a_bytes(S2A_LIST_THROWN_PIECE));
    if (o->hit_taken < HIT_BREAK)
        return;
    piece = break_into_piece(slot, 0x9C);
    if (piece < 0)
        return;
    g.objects[piece].vy_hi = 0xFA;
    object_apply_velocity_y((unsigned)piece);
    g.objects[piece].vy_hi = 0;
}

/*
 * @routine 051B:02F LoadThenStepListBreakAtFive
 * WHAT IT DOES: In state 0 loads the record and sets sprite set 7 and frame 7. Later steps its list; at 5 hits it plays sound $82,
 * records its event, becomes the kind in its start argument (timer $10, state 0) and starts a kind $9B object in a free slot
 * from $50 at its place.
 * WAITS: no.
 */
void stage2_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        o->sprite_set = 7;
        o->frame = 7;
        return;
    }
    object_step_frames(slot, stage2_a_bytes(S2A_LIST_BREAK_AT_FIVE));
    if (o->hit_taken < HIT_BREAK)
        return;
    sound_play(0x82);
    break_into_piece(slot, 0x9B);
}

/*
 * @routine 051B:0FE LoadOrFallAlongListByTimer
 * @routine 051B:135 StepListByTimerWithGravity
 * WHAT IT DOES: In state 0 loads the record and takes its two speeds from the four-byte row of a table its timer (work_d) picks.
 * Later steps the animation list the timer picks, applies gravity without a limit and moves.
 * WAITS: no.
 */
void stage2_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned row;

    if (o->state != 0) {
        object_step_frames(slot, stage2_a_list_by_word(S2A_FALL_LISTS, o->work_d));
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        return;
    }
    object_load_record(slot);
    row = (uint8_t)(o->work_d << 2);
    o->vx_lo = stage2_a_bytes(S2A_RELEASE_SPEEDS)[row];
    o->vx_hi = stage2_a_bytes(S2A_RELEASE_SPEEDS)[row + 1u];
    o->vy_lo = stage2_a_bytes(S2A_RELEASE_SPEEDS)[row + 2u];
    o->vy_hi = stage2_a_bytes(S2A_RELEASE_SPEEDS)[row + 3u];
}

/*
 * @routine 051B:195 BounceSpeeds051B
 * @routine 051B:203 StepListThenFallOrLeave051B
 * WHAT IT DOES: In state 0 loads the record, sets sprite set 4 and picks one of eight speed rows at random. Later steps its list;
 * below the first screen (Y high above 0 and not negative) it is cleared, else gravity takes its speed up and it moves.
 * WAITS: no.
 */
void stage2_kind_3d(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned row;

    if (o->state == 0) {
        object_load_record(slot);
        o->sprite_set = 4;
        row = (uint8_t)((next_random(g.random) & 0x07u) << 2);
        o->vx_lo = stage2_a_bytes(S2A_BOUNCE_SPEEDS)[row];
        o->vx_hi = stage2_a_bytes(S2A_BOUNCE_SPEEDS)[row + 1u];
        o->vy_lo = stage2_a_bytes(S2A_BOUNCE_SPEEDS)[row + 2u];
        o->vy_hi = stage2_a_bytes(S2A_BOUNCE_SPEEDS)[row + 3u];
        return;
    }
    object_step_frames(slot, stage2_a_bytes(S2A_LIST_FALL_OR_LEAVE));
    if (o->y_hi != 0 && (o->y_hi & 0x80) == 0) {
        object_clear(slot);
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 051B:286 LoadThenSpawnWhileScrolling
 * WHAT IT DOES: In state 0 loads the record. Later, while the screen scrolls right, it counts the 16-bit timer (work_d high,
 * work_e low) down. At zero (and in state 0) it looks in slots $30, $32 and $34 for a pair whose two kinds are zero, clears the
 * first, starts a kind $22 object there at its place and sets its timer from a four-entry table by a random number.
 * WAITS: no.
 */
void stage2_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned at;
    unsigned index;

    if (o->state == 0) {
        object_load_record(slot);
    } else {
        unsigned left;

        if (g.speed_x[0] == 0 || (g.speed_x[0] & 0x80) != 0)
            return;
        left = (unsigned)(o->work_d << 8 | o->work_e);
        if (left != 0) {
            left--;
            o->work_e = (uint8_t)left;
            o->work_d = (uint8_t)(left >> 8);
            return;
        }
    }
    for (at = SLOT_FIRST_FREE; at < 0x36u; at += 2u)
        if ((g.objects[at].kind | g.objects[at + 1u].kind) == 0)
            break;
    if (at >= 0x36u)
        return;
    object_clear(at);
    object_start_at_place(0x22, slot, at);
    index = (uint8_t)((next_random(g.random) & 0x03u) << 1);
    o->work_e = stage2_a_bytes(S2A_SPAWN_TIMERS)[index];
    o->work_d = stage2_a_bytes(S2A_SPAWN_TIMERS)[index + 1u];
}
