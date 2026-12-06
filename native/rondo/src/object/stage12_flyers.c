/*
 * stage12_flyers.c: stage 12's flying kinds (the objects' overlay at sector 12D9): the homing bit ($29) and the two that fly out of
 * slot $10 ($2E and $30), written from the reference C (calls_b34.c, calls_b40.c, stage0c_objects_c.c) and checked against the
 * overlay's bytes on the disc.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage12_tables.h"
#include "math/math.h"
#include "object/stage12.h"
#include "player/player.h"

#define LEADER_SLOT 0x10u               /* the boss these follow */
#define KIND_SPENT 0x9Cu

static uint8_t random_byte(void)
{
    return next_random(&g.random);
}

static uint8_t angle_to_player(unsigned slot)
{
    const Object *o = &g.objects[slot];
    const Object *p = &g.objects[PLAYER_SLOT];

    return angle_between(object_px_x(o), object_px_y(o), object_px_x(p), object_px_y(p));
}

/* ---- kind $29: the homing bit ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 */
    uint8_t frames;                     /* place 1: counts every frame */
    uint16_t speed;                     /* places 2 (high) and 3 (low): 8.8 */
} Stage12Bit;
OBJECT_OWN_FITS(Stage12Bit);

#define LEADER_KIND_BITS 0x28u          /* the kind slot $10 holds while its bits fly */
#define LEADER_STATE_END 0x04u          /* and the state it ends them in */
#define BIT_START_SPEED_HIGH 0x04u
#define BIT_SLOW_HIGH 0x02u             /* its speed's high byte below this and low byte below $80: it turns */
#define BIT_SLOW_LOW 0x80u
#define BIT_SLOWING 0x0020u

/*
 * @routine 12DC:03E HomingBit12DC
 * WHAT IT DOES: Kind $29. Counts its frames. Its record, the angle to the player and a speed of $04xx; afterwards, once slot $10 is
 * no longer kind $28 or is in state 4, it becomes kind $9C. Otherwise it plays its list, flies on its angle at its speed, and while
 * that speed is under $0280 (high byte under 2 and low byte under $80) turns one step toward the player; else its speed falls by $20.
 * WAITS: no.
 */
void stage12_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Bit *b = OBJECT_OWN(Stage12Bit, o);
    const Object *leader = &g.objects[LEADER_SLOT];

    b->frames++;
    if (o->state == 0) {
        (void)object_load_record(slot);
        b->angle = angle_to_player(slot);
        b->speed = (uint16_t)((b->speed & 0x00FFu) | BIT_START_SPEED_HIGH << 8);
        return;
    }
    if (leader->kind != LEADER_KIND_BITS || leader->state == LEADER_STATE_END) {
        o->kind = KIND_SPENT;
        o->state = 0;
        return;
    }
    (void)object_play_list(slot, stage12_bit_list());
    object_set_velocity_from_angle(o, b->angle, b->speed);
    object_apply_velocity(slot);
    if ((b->speed >> 8) < BIT_SLOW_HIGH && (b->speed & 0xFFu) < BIT_SLOW_LOW) {
        b->angle = turn_angle_toward(b->angle, angle_to_player(slot), 1);
        return;
    }
    b->speed = (uint16_t)(b->speed - BIT_SLOWING);
}

/* ---- kind $2E: a scatter from slot $10 ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0: its heading */
    uint8_t speed;                      /* place 1: the high byte of its speed, which falls by 1 a frame to 0 */
} Stage12Scatter;
OBJECT_OWN_FITS(Stage12Scatter);

#define SCATTER_VY_HIGH 0xE8u
#define SCATTER_HEADING_MASK 0x7Fu
#define SCATTER_SPEED_MASK 0x1Fu
#define SCATTER_SPEED_BASE 0x08u

/*
 * @routine 12DD:259 SlowingFlight12DD
 * WHAT IT DOES: Plays its list and flies on its heading at its speed, which is one slower a frame (in whole pixels); at 0 it goes.
 * WAITS: no.
 */
static void slowing_flight(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Scatter *s = OBJECT_OWN(Stage12Scatter, o);

    (void)object_play_list(slot, stage12_slowing_list());
    object_set_velocity_from_angle(o, s->angle, (uint16_t)(s->speed << 8));
    object_apply_velocity(slot);
    if (--s->speed == 0)
        object_clear(slot);
}

/*
 * @routine 12DD:20F ScatterFromSlot16_12DD
 * WHAT IT DOES: Kind $2E. Each frame it is put at slot $10's place and moved by a step of X by slot $10's facing and $E8 of Y. Its
 * record on the first; then a heading ($40 or $C0 by the facing, plus 0 to $7F at random) and a speed of 8 to $27 whole pixels, and it
 * flies; afterwards it flies slowing.
 * WAITS: no.
 */
void stage12_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Scatter *s = OBJECT_OWN(Stage12Scatter, o);
    const Object *leader = &g.objects[LEADER_SLOT];

    object_copy_place(LEADER_SLOT, slot);
    object_set_vx_whole(o, stage12_scatter_step(leader->facing_left));
    object_set_vy_whole(o, SCATTER_VY_HIGH);
    object_apply_velocity(slot);
    if (o->state != 0) {
        slowing_flight(slot);
        return;
    }
    (void)object_load_record(slot);
    s->angle = (uint8_t)((random_byte() & SCATTER_HEADING_MASK) + stage12_scatter_heading(leader->facing_left));
    s->speed = (uint8_t)((random_byte() & SCATTER_SPEED_MASK) + SCATTER_SPEED_BASE);
    object_set_velocity_from_angle(o, s->angle, (uint16_t)(s->speed << 8));
    object_apply_velocity(slot);
}

/* ---- kind $30: the slow homing and bobbing flyer ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0: its heading */
    uint16_t speed;                     /* places 1 (high) and 2 (low): 8.8 */
    uint8_t bob;                        /* place 3: its Y speed's angle */
    uint8_t frames;                     /* place 4: counts every frame */
} Stage12Hover;
OBJECT_OWN_FITS(Stage12Hover);

#define HOVER_START_VY_HIGH 0xF6u
#define HOVER_START_SPEED_HIGH 0x03u
#define HOVER_STOP_HIGH 0x02u           /* its speed's high byte below this with a zero low byte: the slowing stops */
#define HOVER_SLOWING 0x0020u
#define HOVER_BOX_ON 0x02u
#define HOVER_BOB_STEP 0x04u
#define HOVER_BOB_SCALE 0x0100u         /* its Y speed: this scaled by the bob's cosine */
#define LEADER_KIND_HOVER 0x2Cu         /* the kind slot $10 holds while they live */
#define LEADER_STATE_HOVER_END 0x06u

/*
 * @routine 12DD:2C0 SlowHomeAndBob12DD
 * WHAT IT DOES: Plays its list and flies on its heading at its speed. Once the speed is down to $0100 (or less) its hit box is 2;
 * until then the speed falls by $20 a frame. It turns one step toward the player; its Y speed is $0100 scaled by the cosine of its
 * bob, which grows by 4. Unless slot $10 is kind $2C and not in state 6, it becomes kind $9C.
 * WAITS: no.
 */
static void hover(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Hover *h = OBJECT_OWN(Stage12Hover, o);
    const Object *leader = &g.objects[LEADER_SLOT];
    uint32_t product;

    (void)object_play_list(slot, stage12_hover_list());
    object_set_velocity_from_angle(o, h->angle, h->speed);
    object_apply_velocity(slot);
    if ((h->speed >> 8) < HOVER_STOP_HIGH && (h->speed & 0xFFu) == 0)
        o->hitbox_on = HOVER_BOX_ON;
    else
        h->speed = (uint16_t)(h->speed - HOVER_SLOWING);
    h->angle = turn_angle_toward(h->angle, angle_to_player(slot), 1);
    product = scale_by_cosine(h->bob, HOVER_BOB_SCALE);
    o->vy = (int16_t)((uint16_t)(((uint8_t)(product >> 16)) << 8) | (uint8_t)(product >> 8));
    object_apply_velocity_y(slot);
    h->bob = (uint8_t)(h->bob + HOVER_BOB_STEP);
    if (leader->kind == LEADER_KIND_HOVER && leader->state != LEADER_STATE_HOVER_END)
        return;
    o->kind = KIND_SPENT;
    o->state = 0;
}

/*
 * @routine 12DD:284 StartAngleByFacingArg12DD
 * WHAT IT DOES: Kind $30. Counts its frames. Its record, a step of X by its facing and $F6 of Y, a heading by its facing and start
 * argument and a speed of $03xx; afterwards it flies slowing, homing and bobbing.
 * WAITS: no.
 */
void stage12_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Hover *h = OBJECT_OWN(Stage12Hover, o);

    h->frames++;
    if (o->state != 0) {
        hover(slot);
        return;
    }
    (void)object_load_record(slot);
    /* Kind $30 is started only by stage12_lead.c in a slot object_find_free emptied (its speeds and its own state all 0): the speeds' low
       bytes are 0, and so is the own speed's low byte. */
    o->vx = stage12_start_step(o->facing_left);
    o->vy = (int16_t)(HOVER_START_VY_HIGH << 8);
    object_apply_velocity(slot);
    h->angle = stage12_start_angle((unsigned)((uint8_t)(o->facing_left << 2) + o->start_arg));
    h->speed = (uint16_t)(HOVER_START_SPEED_HIGH << 8);
}
