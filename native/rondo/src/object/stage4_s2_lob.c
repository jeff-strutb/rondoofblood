/*
 * stage4_s2_lob.c: stage 4's object that throws itself on an arc (kind $23) and the one that falls and becomes debris (kind $24):
 * the record's enemies_stage04_temp.c, StartLobTowardPlayer and StepLobArc (07DC:1E6, 07DC:231) and
 * FallAnimatedThenBecomeKind9B (07DC:250).
 */
#include "data/stage4_s2_tables.h"
#include "object/object.h"
#include "object/stage4_s2.h"

#define DEBRIS_KIND 0x9Bu

/*
 * @routine 07DC:231 StepLobArc
 * WHAT IT DOES: The later frames of the arc: steps the frame list, makes the Y speed grow by $24 and moves the object.
 * WAITS: no.
 */
static void step_lob_arc(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned low;

    (void)object_step_frames(slot, stage4_lob_list());
    low = o->vy_lo + 0x24u;
    o->vy_lo = (uint8_t)low;
    o->vy_hi = (uint8_t)(o->vy_hi + (low > 0xFFu));
    object_apply_velocity(slot);
}

/*
 * @routine 07DC:1E6 StartLobTowardPlayer
 * WHAT IT DOES: In state 0 it loads its record and throws itself on an arc toward the player: an X speed from a table of words by
 * the player's distance along X (one per 32 pixels), the Y speed -$0480, reversed in X when the player is on its left. In any
 * other state it runs the arc's step.
 * WAITS: no.
 */
void stage4_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    if (o->state != 0) {
        step_lob_arc(slot);
        return;
    }
    (void)object_load_record(slot);
    o->vy_hi = 0xF0;
    object_apply_velocity_y(slot);
    speed = stage4_lob_speed((uint8_t)((object_distance_x(slot).distance >> 5) << 1));
    o->vx_hi = (uint8_t)(speed >> 8);
    o->vx_lo = (uint8_t)speed;
    o->vy_hi = 0xFB;
    o->vy_lo = 0x80;
    if (object_side_of_player(slot) & 0x01u)
        object_negate_velocity_x(slot);
}

/*
 * @routine 07DC:250 FallAnimatedThenBecomeKind9B
 * WHAT IT DOES: In state 0 it loads its record and, when the player is on its left (bit 0 of the side), reverses its X speed. In
 * any other state it counts its wait (work_e) down; at zero it becomes kind $9B in state 0. Until then it steps the frame list its
 * life timer (work_d) picks, applies gravity without a limit and moves.
 * WAITS: no.
 */
void stage4_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        if (object_side_of_player(slot) & 0x01u)
            object_negate_velocity_x(slot);
        return;
    }
    if (--o->work_e == 0) {
        o->kind = DEBRIS_KIND;
        o->state = 0;
        return;
    }
    (void)object_step_frames(slot, stage4_fall_list((uint8_t)(o->work_d << 1)));
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}
