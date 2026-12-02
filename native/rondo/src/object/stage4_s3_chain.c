/*
 * stage4_s3_chain.c: stage 4's chain of segments and its emitter (kinds $34, $35 and $37; the record's
 * src/rondo/object/stage04_objects_f.c, 07DE:134 to 07DE:28C). A segment follows its body, waits for it, then swings on a pendulum
 * out along the chain; the head takes the frame that looks at the player; the emitter starts one of eight kinds in turn.
 */
#include "data/stage4_s3_tables.h"
#include "math/math.h"
#include "object/stage4_s3.h"

#define SLOT_EMIT_FIRST 0x20u           /* the slots the emitter's objects take: $20 to $27 */
#define SLOT_EMIT_END 0x28u
#define EMIT_AT_START 4u                /* the emissions it makes when it starts */
#define EMIT_KIND_MASK 0x07u
#define SEGMENT_BODY_STATE 3u           /* the body's state from which its segments go on */
#define SEGMENT_WAIT 0x40u
#define SEGMENT_SOUND 0x10u
#define KIND_DEBRIS 0x9Bu
#define CHAIN_RADIUS_STEPS 6u           /* the radius grows to six steps */
#define CHAIN_FIRST_DROP 4u             /* the first segment is four down from the body */
#define RASTER_EFFECT_CHAIN 0x19u
#define RASTER_ARG_CHAIN 0xC8u
#define PEND_SCALE 0x0400u              /* the swing's acceleration scale */

/*
 * @routine 07DE:14C SegmentWaitForBody07DE
 * WHAT IT DOES: Follows its body (the slot in work_l); once the body is in state 3, counts piece_next (work_d) out, takes its frame
 * (by its number in work_m) and a wait of $40.
 * WAITS: no.
 */
static void segment_wait_for_body(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t body = o->work_l;

    object_copy_place(body, slot);
    if (g.objects[body].state < SEGMENT_BODY_STATE)
        return;
    if (--o->work_d != 0)
        return;
    o->frame = stage4_s3_byte(S4S3_SEGMENT_FRAMES, o->work_m);
    o->work_e = SEGMENT_WAIT;
    o->state++;
}

/*
 * @routine 07DE:1FE PlaceAlongChain07DE
 * WHAT IT DOES: Places itself at radius work_j:work_k and angle work_e from the segment before: the first from two slots before and
 * 4 down, the others from the one before.
 * WAITS: no.
 */
static void place_along_chain(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->work_m != 0) {
        object_copy_place(slot - 1u, slot);
    } else {
        object_copy_place(slot - 2u, slot);
        if ((unsigned)o->y_lo + CHAIN_FIRST_DROP > 0xFFu)
            o->y_hi++;
        o->y_lo = (uint8_t)(o->y_lo + CHAIN_FIRST_DROP);
    }
    object_set_velocity_from_angle(o, o->work_e, (uint16_t)(o->work_j << 8 | o->work_k));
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
    uint32_t product;
    unsigned sum;
    uint8_t row, add;

    o->sprite_attr = g.objects[o->work_l].sprite_attr;
    place_along_chain(slot);
    if (o->work_n != 0 && --o->work_n == 0) {
        object_sound_if_on_first_screen(SEGMENT_SOUND, slot);
        o->kind = KIND_DEBRIS;
        o->state = 0;
        return;
    }
    if (o->work_j < CHAIN_RADIUS_STEPS) {
        unsigned radius = (unsigned)o->work_k + 0x08u;

        o->work_k = (uint8_t)radius;
        if (radius > 0xFFu)
            o->work_j++;
    }
    product = scale_by_cosine(o->work_g, PEND_SCALE);
    sum = (unsigned)o->work_f + (uint8_t)(product >> 8);
    o->work_f = (uint8_t)sum;
    o->work_e = (uint8_t)(o->work_e + (uint8_t)(product >> 16) + (sum > 0xFFu));
    row = (uint8_t)(o->work_i & 0x03u);
    add = (uint8_t)stage4_s3_word(S4S3_SEGMENT_PULLS, row);
    sum = (unsigned)o->work_h + add;
    o->work_h = (uint8_t)sum;
    sum = (unsigned)o->work_g + (uint8_t)(stage4_s3_word(S4S3_SEGMENT_PULLS, row) >> 8) + (sum > 0xFFu);
    o->work_g = (uint8_t)sum;
    if (sum <= 0xFFu)
        return;
    o->work_e = SEGMENT_WAIT;
    o->work_f = 0;
    o->work_i++;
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
    default: break;
    }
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
    const Object *player = &g.objects[0];
    uint8_t angle;

    o->sprite_attr = before->sprite_attr;
    object_copy_place(slot - 1u, slot);
    angle = angle_between((uint16_t)(o->x_hi << 8 | o->x_lo), (uint16_t)(o->y_hi << 8 | o->y_lo),
                          (uint16_t)(player->x_hi << 8 | player->x_lo), (uint16_t)(player->y_hi << 8 | player->y_lo));
    o->frame = (uint8_t)(((uint8_t)(angle + 0x10u) >> 5) + 0x85u);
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
    default: break;
    }
}

/*
 * @routine 07DE:28C EmitOneOfEight07DE
 * @routine 07DE:2B1 FindEmptyOf20to27_07DE
 * WHAT IT DOES: Counts piece_place (work_e) up and, a slot of $20-$27 free, starts the kind the table gives there with the wait
 * start_arg.
 * WAITS: no.
 */
static void emit_one_of_eight(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    o->work_e++;
    to = object_find_free(SLOT_EMIT_FIRST, SLOT_EMIT_END);
    if (to < 0)
        return;
    object_start_at_place((uint8_t)stage4_s3_byte(S4S3_EMIT_KINDS, o->work_e & EMIT_KIND_MASK), slot, (unsigned)to);
    o->work_d = o->start_arg;
}

/*
 * @routine 07DE:267 EmitFourThenWait07DE
 * WHAT IT DOES: State 0: loads the record, sets raster effect $19 with argument $C8 and emits four times. Later counts work_d out
 * between emissions.
 * WAITS: no.
 */
void stage4_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        if (o->work_d == 0)
            emit_one_of_eight(slot);
        else
            o->work_d--;
        return;
    }
    (void)object_load_record(slot);
    g.raster_effect = RASTER_EFFECT_CHAIN;
    g.raster_arg = RASTER_ARG_CHAIN;
    for (unsigned i = 0; i < EMIT_AT_START; i++)
        emit_one_of_eight(slot);
}
