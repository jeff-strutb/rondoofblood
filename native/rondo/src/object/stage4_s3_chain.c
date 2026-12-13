/*
 * stage4_s3_chain.c: stage 4's chain of segments and its emitter (kinds $34, $35 and $37; the record's
 * src/rondo/object/stage04_objects_f.c, 07DE:134 to 07DE:28C). A segment follows its body, waits for it, then swings on a pendulum
 * out along the chain; the head takes the frame that looks at the player; the emitter starts one of eight kinds in turn.
 */
#include "data/stage4_s3_tables.h"
#include "math/math.h"
#include "object/stage4_s3.h"

#define EMIT_FIRST OBJECT_FIRST_LOOSE_WIDE /* the emitter's objects take the eight places before the loose objects' */
#define EMIT_END (EMIT_FIRST + 8u)
#define EMIT_AT_START 4u                /* the emissions it makes when it starts */
#define EMIT_KIND_MASK 0x07u
#define SEGMENT_BODY_STATE 3u           /* the body's state from which its segments go on */
#define SEGMENT_START_ANGLE 0x4000u     /* the angle $40 (8.8) a segment starts at, and the swing starts over at */
#define SEGMENT_SOUND 0x10u
#define KIND_DEBRIS 0x9Bu
#define CHAIN_RADIUS_LIMIT 0x0600u      /* the radius (8.8) grows to six whole steps */
#define CHAIN_FIRST_DROP 4u             /* the first segment is four down from the body */
#define RASTER_EFFECT_CHAIN 0x19u
#define RASTER_ARG_CHAIN 0xC8u
#define PEND_SCALE 0x0400u              /* the swing's acceleration scale */

/* Kind $35, a segment of the chain: its own state is stage4.h's Stage4Segment (its attack power, counted down to its end, is the hit
   tests' hit kind). */
/* The whole part of an 8.8 value (an angle, as the original's high byte). */
static inline uint8_t fixed_whole(uint16_t value) { return (uint8_t)(value / 256u); }
/* An 8.8 value from its two bytes, and back. */
static inline uint16_t fixed_of(uint8_t whole, uint8_t fraction) { return (uint16_t)((unsigned)whole << 8 | fraction); }
static inline uint16_t object_segment_angle(const Object *o)
{
    const Stage4Segment *s = OBJECT_OWN(const Stage4Segment, o);

    return fixed_of(s->angle_whole, s->angle_fraction);
}
static inline void object_set_segment_angle(Object *o, uint16_t angle)
{
    OBJECT_OWN(Stage4Segment, o)->angle_whole = fixed_whole(angle);
    OBJECT_OWN(Stage4Segment, o)->angle_fraction = (uint8_t)angle;
}
static inline uint16_t object_segment_phase(const Object *o)
{
    const Stage4Segment *s = OBJECT_OWN(const Stage4Segment, o);

    return fixed_of(s->phase_whole, s->phase_fraction);
}
static inline void object_set_segment_phase(Object *o, uint16_t phase)
{
    OBJECT_OWN(Stage4Segment, o)->phase_whole = fixed_whole(phase);
    OBJECT_OWN(Stage4Segment, o)->phase_fraction = (uint8_t)phase;
}
static inline uint16_t object_segment_radius(const Object *o)
{
    const Stage4Segment *s = OBJECT_OWN(const Stage4Segment, o);

    return fixed_of(s->radius_whole, s->radius_fraction);
}
static inline void object_set_segment_radius(Object *o, uint16_t radius)
{
    OBJECT_OWN(Stage4Segment, o)->radius_whole = fixed_whole(radius);
    OBJECT_OWN(Stage4Segment, o)->radius_fraction = (uint8_t)radius;
}
#define SEGMENT_SWINGS(o) (OBJECT_OWN(Stage4Segment, o)->swings)
#include "object/stage4_s3_chain_own.h"   /* its own state's view: ChainEmitter */
#include "system/fault.h"

#define EMITTER_WAIT(o) (OBJECT_OWN(ChainEmitter, o)->wait)
#define EMITTER_COUNT(o) (OBJECT_OWN(ChainEmitter, o)->count)

/*
 * @routine 07DE:14C SegmentWaitForBody07DE
 * WHAT IT DOES: Follows its body (the slot in SEGMENT_PARENT); once the body is in state 3, counts SEGMENT_DELAY out, takes its frame
 * (by its SEGMENT_NUMBER) and the angle $40.
 * WAITS: no.
 */
static void segment_wait_for_body(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t body = SEGMENT_PARENT(o);

    object_copy_place(body, slot);
    if (g.objects[body].state < SEGMENT_BODY_STATE)
        return;
    if (--SEGMENT_DELAY(o) != 0)
        return;
    o->frame = stage4_s3_segment_frame(SEGMENT_NUMBER(o));
    object_set_segment_angle(o, SEGMENT_START_ANGLE);     /* whole: the angle's fraction is first written below (line of the swing), after this state: 0 here (the segment was emptied) */
    o->state++;
}

/*
 * @routine 07DE:1FE PlaceAlongChain07DE
 * WHAT IT DOES: Places itself at radius (object_segment_radius) and angle (the whole part of object_segment_angle) from the segment before: the first from two slots before and
 * 4 down, the others from the one before.
 * WAITS: no.
 */
static void place_along_chain(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (SEGMENT_NUMBER(o) != 0) {
        object_copy_place(slot - 1u, slot);
    } else {
        object_copy_place(slot - 2u, slot);
        object_set_px_y(o, (uint16_t)(object_px_y(o) + CHAIN_FIRST_DROP));
    }
    object_set_velocity_from_angle(o, fixed_whole(object_segment_angle(o)), object_segment_radius(o));
    object_apply_velocity(slot);
}

/*
 * @routine 07DE:176 SegmentSwing07DE
 * WHAT IT DOES: Takes the body's attribute and its place along the chain; its attack power out, becomes kind $9B with sound $10.
 * Else swings: the radius grows to six steps, and the angle swings by a pendulum of two accelerations.
 * WAITS: no.
 */
static void segment_swing(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint32_t total;
    uint16_t pull;

    o->sprite_attr = g.objects[SEGMENT_PARENT(o)].sprite_attr;
    place_along_chain(slot);
    if (HIT_KIND(o) != 0 && --HIT_KIND(o) == 0) {
        object_sound_if_on_first_screen(SEGMENT_SOUND, slot);
        o->kind = KIND_DEBRIS;
        o->state = 0;
        return;
    }
    if (object_segment_radius(o) < CHAIN_RADIUS_LIMIT)
        object_set_segment_radius(o, (uint16_t)(object_segment_radius(o) + 0x08u));
    object_set_segment_angle(o, (uint16_t)(object_segment_angle(o) + scale_by_cosine(fixed_whole(object_segment_phase(o)), PEND_SCALE)));
    pull = stage4_s3_segment_pull(SEGMENT_SWINGS(o) & 0x03u);
    total = (uint32_t)object_segment_phase(o) + pull;
    object_set_segment_phase(o, (uint16_t)total);
    if (total <= 0xFFFFu)
        return;
    object_set_segment_angle(o, SEGMENT_START_ANGLE);
    SEGMENT_SWINGS(o)++;
}

/*
 * @routine 07DE:134 ByState07DEC934
 * WHAT IT DOES: A segment of the chain, by state (the table at $C946): the record loaded, waiting for the body, swinging.
 * WAITS: no.
 */
void stage4_kind_35(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: (void)object_load_record(slot); break;
    case 1: segment_wait_for_body(slot); break;
    case 2: segment_swing(slot); break;
    /* The original's table has 3 entries (0 to 2), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fault("stage4_kind_35", "state", g.objects[slot].state, 3);
        break;
    }
}

/* The eighth of the turn an angle falls in, counted from the angle less $10 (the head's frame looks that way). */
static uint8_t angle_octant(uint8_t angle)
{
    return (uint8_t)((uint8_t)(angle + 0x10u) >> 5);
}

/*
 * @routine 07DE:247 FaceFrameTowardPlayer07DE
 * WHAT IT DOES: Takes the attribute and place of the slot below and the frame for the angle to the player, in eighths from frame $85.
 * WAITS: no.
 */
static void face_frame_toward_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *before = &g.objects[slot - 1u];
    const Object *player = the_player();
    uint8_t angle;

    o->sprite_attr = before->sprite_attr;
    object_copy_place(slot - 1u, slot);
    angle = angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
    o->frame = (uint8_t)(angle_octant(angle) + 0x85u);
}

/*
 * @routine 07DE:231 ByState07DECA31
 * WHAT IT DOES: The chain's head, by state (the table at $CA43): the record loaded, then the frame that looks at the player.
 * WAITS: no.
 */
void stage4_kind_34(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: (void)object_load_record(slot); break;
    case 1: face_frame_toward_player(slot); break;
    /* The original's table has 2 entries (0 to 1), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fault("stage4_kind_34", "state", g.objects[slot].state, 2);
        break;
    }
}

/*
 * @routine 07DE:28C EmitOneOfEight07DE
 * @routine 07DE:2B1 FindEmptyOf20to27_07DE
 * WHAT IT DOES: Counts EMITTER_COUNT up and, one of its eight places free, starts the kind the table gives there with the wait
 * start_arg.
 * WAITS: no.
 */
static void emit_one_of_eight(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    EMITTER_COUNT(o)++;
    to = object_find_free(EMIT_FIRST, EMIT_END);
    if (to < 0)
        return;
    object_start_at_place(stage4_s3_emit_kind(EMITTER_COUNT(o) & EMIT_KIND_MASK), slot, (unsigned)to);
    EMITTER_WAIT(o) = o->start_arg;
}

/*
 * @routine 07DE:267 EmitFourThenWait07DE
 * WHAT IT DOES: State 0: loads the record, sets raster effect $19 with argument $C8 and emits four times. Later counts EMITTER_WAIT out
 * between emissions.
 * WAITS: no.
 */
void stage4_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        if (EMITTER_WAIT(o) == 0)
            emit_one_of_eight(slot);
        else
            EMITTER_WAIT(o)--;
        return;
    }
    (void)object_load_record(slot);
    g.raster_effect = RASTER_EFFECT_CHAIN;
    g.raster_arg = RASTER_ARG_CHAIN;
    for (unsigned i = 0; i < EMIT_AT_START; i++)
        emit_one_of_eight(slot);
}
