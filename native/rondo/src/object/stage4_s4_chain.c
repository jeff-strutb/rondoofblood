/*
 * stage4_s4_chain.c: kind $39's chain (the record's stage_unreached_c.c, 07DF:549 to 07DF:711, runs D549 to D845): a row of kind $39
 * objects the stage sets up from the first one, which swing about each other on angles and shake the anchors.
 *
 * The kind's own bytes: work_d a count, work_e a radius or a wait, work_f an angle, work_g the slot it swings about, work_h a count,
 * work_i its way ($0 anchor, 1 still, 2 second link, 3 end, 4 the tail), work_j the last link's slot, work_k its frame count.
 */
#include "data/stage4_s4_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage4_s4.h"
#include "video/video.h"

#define NEXT(o) ((o)->work_d)
#define KIND_CHAIN 0x39u

#define SLOT_BOX 0x2Cu                  /* the chain's slots: $2C, then $2D to $3E, then the nine above the first */
#define SLOT_FIRST_OF_EIGHTEEN 0x2Du
#define SLOT_TAIL_START 0x36u
#define SLOT_ROPE 0x50u
#define SLOT_ANCHOR_A 0x4Cu
#define SLOT_ANCHOR_B 0x51u
#define LINKS_UP 9u
#define LINKS_MORE 18u
#define LINK_STEP 0x10u
#define SCROLL_BAND_Y 3u                /* the scroll entry the sag and shake use */
#define SCROLL_SLOT_DOOR_X_HI 6u
#define SCROLL_X_LO_LIMIT 0xB0u
#define SLOT_FIRST_SCAN 0x10u
#define SLOT_END_SCAN 0x58u
#define KIND_THROWER 0x25u
#define STRIP_WORDS 16u
#define STRIP_A 0x062Cu
#define STRIP_B 0x066Cu
#define STRIP_HIGH 0x73u

/*
 * @routine 07DF:549 LeaveWhenClearedAtEnd07DF
 * WHAT IT DOES: With the door ready, the camera past $06B0 and no object of kind $25 in slots $10-$57: sub-step 3, attack flags 2, and
 * on.
 * WAITS: no.
 */
void stage4_chain_leave_when_cleared(unsigned slot)
{
    if (g.door_ready == 0)
        return;
    if (g.scroll_x_hi[0] < SCROLL_SLOT_DOOR_X_HI)
        return;
    if (g.scroll_x_hi[0] == SCROLL_SLOT_DOOR_X_HI && g.scroll_x_lo[0] < SCROLL_X_LO_LIMIT)
        return;
    for (unsigned other = SLOT_FIRST_SCAN; other < SLOT_END_SCAN; other++)
        if (g.objects[other].kind == KIND_THROWER)
            return;
    g.sub_step = 0x03;
    g.hit_attack_flags = 0x02;
    g.objects[slot].state++;
}

/* @routine 07DF:6CC LoadRecordInSlotY07DF plus ClearObjectInY, StartObjectAtPlace: a fresh kind $39 object in `other`, where `slot` is,
   its record loaded. */
static Object *new_link(unsigned slot, unsigned other)
{
    object_clear(other);
    object_start_at_place(KIND_CHAIN, slot, other);
    (void)object_load_record(other);
    return &g.objects[other];
}

/*
 * @routine 07DF:579 SetUpSlotChain07DF
 * WHAT IT DOES: State 2 of kind $39's first object. Clears the attack flags, steps the state on and starts kind $39 objects: nine in the
 * slots above its own, each $10 pixels higher than the one before and a pixel right, each naming the slot before it in work_g
 * (the ninth takes frame 2); one in slot $2C naming the ninth; then eighteen in slots $2D to $3E, naming the slots a table gives.
 * Then sets work_e $0A in slots $36 and $2D and clears the object's frame.
 * WAITS: no.
 */
void stage4_chain_set_up(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned other = slot + 1u;
    uint16_t y = (uint16_t)(o->y_hi << 8 | o->y_lo);

    g.hit_attack_flags = 0;
    o->state++;
    o->work_e = 0;
    o->work_i = 0;
    o->work_f = 0xC0;
    o->work_h = 0xA0;
    o->work_g = (uint8_t)slot;
    for (unsigned n = 0; n < LINKS_UP; n++, other++) {
        Object *link = new_link(slot, other);

        link->work_g = (uint8_t)(other - 1u);
        link->work_e = 0x10;
        link->work_f = 0xC0;
        link->work_h = 0xA0;
        link->state = o->state;
        y = (uint16_t)(y - LINK_STEP);
        link->y_lo = (uint8_t)y;
        link->y_hi = (uint8_t)(y >> 8);
        link->x_lo++;
        link->frame = 0x01;
    }
    other--;
    g.objects[other].frame = 0x02;
    o->work_j = (uint8_t)other;
    {
        Object *box = &g.objects[SLOT_BOX];

        object_clear(SLOT_BOX);
        box->work_g = o->work_j;
        object_start_at_place(KIND_CHAIN, slot, SLOT_BOX);
        (void)object_load_record(SLOT_BOX);
        box->work_e = 0x0A;
        box->work_h = 0xA0;
        box->state = o->state;
        box->frame = 0x14;
        box->work_i = 0x02;
    }
    for (other = SLOT_FIRST_OF_EIGHTEEN; other < SLOT_FIRST_OF_EIGHTEEN + LINKS_MORE; other++) {
        Object *link = &g.objects[other];

        object_clear(other);
        object_start_at_place(KIND_CHAIN, slot, other);
        (void)object_load_record(other);
        link->work_g = stage4_chain_slot_value((uint8_t)other);
        link->work_e = 0x14;
        link->work_f = 0x00;
        link->work_h = 0xA0;
        link->state = o->state;
        link->work_k = other < SLOT_TAIL_START ? 0x09 : 0x05;
        link->work_i = 0x03;
    }
    g.objects[SLOT_TAIL_START].work_e = 0x0A;
    g.objects[SLOT_FIRST_OF_EIGHTEEN].work_e = 0x0A;
    o->frame = 0;
}

/*
 * @routine 07DF:6D6 StartAheadOfSlot07DF
 * WHAT IT DOES: Starts a kind $39 object in the slot before the object's, $18 left and $30 above it and a screen back, its record loaded,
 * work_h 0, the object's state, frame $15 and work_i 4.
 * WAITS: no.
 */
static void start_ahead_of_slot(unsigned slot)
{
    const Object *o = &g.objects[slot];
    Object *ahead = new_link(slot, slot - 1u);

    ahead->x_lo = (uint8_t)(o->x_lo - 0x18u);
    ahead->x_hi--;
    ahead->y_lo = (uint8_t)(o->y_lo - 0x30u);
    ahead->work_h = 0x00;
    ahead->state = o->state;
    ahead->frame = 0x15;
    ahead->work_i = 0x04;
}

/* The chain's last screen draw: two strips of sixteen tile words. */
static void draw_strips(void)
{
    uint16_t words[2 * STRIP_WORDS];

    for (unsigned i = 0; i < 2 * STRIP_WORDS; i++)
        words[i] = (uint16_t)(STRIP_HIGH << 8 | stage4_chain_tile((uint8_t)i));
    vram_write(STRIP_A, words, STRIP_WORDS);
    vram_write(STRIP_B, words + STRIP_WORDS, STRIP_WORDS);
}

/* Slot $50's start when the end of the chain swings out: a kind $39 object at the box's place. */
static void start_rope(unsigned slot)
{
    Object *rope = new_link(SLOT_BOX, SLOT_ROPE);

    rope->state = g.objects[slot].state;
    rope->frame = 0x17;
    rope->work_i = 0x03;
    rope->vy_hi = rope->y_lo;
}

/*
 * @routine 07DF:711 SwingSlotChain07DF
 * WHAT IT DOES: State 3, by work_i. 1 does nothing. With work_h not 0, counts it down and at 0, in the slot work_g names, runs
 * StartAheadOfSlot07DF. Otherwise 4 adds 4 to the angle work_f and moves $40/256 along it, then moves again with an X speed of $0090
 * only. Any other swings about the slot work_g names: with work_i 2 it first sets the angle $E0; it puts itself at that slot's place
 * and moves by work_e whole pixels at the angle, stores its Y low byte in the Y speed high byte and counts the angle down; on reaching
 * $7F it steps the state on, and with work_i 0 clears the frame and, in the slot work_g names, clears the frames of slots $2C to
 * $30 and $36 to $39, sets work_h $18, keeps the Y low bytes of slots $4C and $51 and writes two strips of 16 tile map words. With
 * work_i 3 it moves at half the angle; at the angle $C0 or $40 it steps the state on and, in slot $36, starts the object in slot $50,
 * and at another angle that is a multiple of 16, not 0, raises work_k; its frame is work_k on the first screen, else 0.
 * WAITS: no.
 */
void stage4_chain_swing(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t mode = o->work_i;
    uint8_t angle;

    if (mode == 0x01)
        return;
    if (o->work_h != 0) {
        if (--o->work_h != 0)
            return;
        if (slot == o->work_g)
            start_ahead_of_slot(slot);
        return;
    }
    if (mode == 0x04) {
        o->work_f = (uint8_t)(o->work_f + 0x04u);
        object_set_velocity_from_angle(o, o->work_f, 0x0040);
        object_apply_velocity(slot);
        o->vx_lo = 0x90;
        o->vx_hi = 0;
        o->vy_lo = 0;
        o->vy_hi = 0;
        object_apply_velocity(slot);
        return;
    }
    if (mode == 0x02)
        o->work_f = 0xE0;
    angle = o->work_f;
    if (mode == 0x03) {
        if (angle == 0xC0 || angle == 0x40) {
            o->state++;
            if (slot == SLOT_TAIL_START)
                start_rope(slot);
        } else if (angle != 0 && (angle & 0x0Fu) == 0) {
            o->work_k++;
        }
        o->frame = 0;
        if (o->x_hi == 0)
            o->frame = o->work_k;
        angle = (uint8_t)((o->work_f >> 1) | (o->work_f & 0x80u));
    }
    object_set_velocity_from_angle(o, angle, (uint16_t)(o->work_e << 8));
    object_copy_place(o->work_g, slot);
    object_apply_velocity(slot);
    o->vy_hi = o->y_lo;
    o->work_f--;
    if (o->work_f != 0x7F)
        return;
    o->state++;
    if (o->work_i != 0)
        return;
    o->frame = 0;
    if (slot != o->work_g)
        return;
    for (unsigned tile = 0; tile < 4; tile++) {
        g.objects[SLOT_FIRST_OF_EIGHTEEN + tile].frame = 0;
        g.objects[SLOT_TAIL_START + tile].frame = 0;
    }
    g.objects[SLOT_BOX].frame = 0;
    o->work_h = 0x18;
    g.objects[SLOT_ANCHOR_A].vy_hi = g.objects[SLOT_ANCHOR_A].y_lo;
    g.objects[SLOT_ANCHOR_B].vy_hi = g.objects[SLOT_ANCHOR_B].y_lo;
    draw_strips();
}

/*
 * @routine 07DF:671 ShakeAnchorOrSag07DF
 * WHAT IT DOES: State 4. With work_i 3 puts the Y low byte at the Y speed high byte less the scroll's Y entry 3. Otherwise, only in the
 * slot work_g names and while work_h is not 0, counts work_h down and sets scroll entry 3 to a random 0 to 7 (to 1 on the last
 * count), then sets the Y low bytes of slots $51, 0 and $4C by that amount (half of it for $4C).
 * WAITS: no.
 */
void stage4_chain_shake(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t shake;

    if (o->work_i == 0x03) {
        o->y_lo = (uint8_t)(o->vy_hi - g.scroll_y_lo[SCROLL_BAND_Y]);
        return;
    }
    if (slot != o->work_g)
        return;
    shake = o->work_h;
    if (shake == 0)
        return;
    if (--o->work_h != 0)
        shake = next_random(g.random) & 0x07u;
    g.scroll_y_lo[SCROLL_BAND_Y] = shake;
    g.objects[SLOT_ANCHOR_B].y_lo = (uint8_t)(g.objects[SLOT_ANCHOR_B].vy_hi - shake);
    g.objects[0].y_lo = (uint8_t)(0xAA - shake);
    g.objects[SLOT_ANCHOR_A].y_lo = (uint8_t)(g.objects[SLOT_ANCHOR_A].vy_hi - (shake >> 1));
}
