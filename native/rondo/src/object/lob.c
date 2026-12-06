/*
 * lob.c: the lob and the faller (lob.h). The record's enemies_stage04_temp.c (StartLobTowardPlayer, StepLobArc and
 * FallAnimatedThenBecomeKind9B, sector 07DC) and enemies_stage08_temp.c and stage08_calls_c.c (StartLobTowardPlayerB, StepLobArcB
 * and FlyArcThenKind9B0D5E, sector 0D5E): the same code, each copy with its own tables (data/lob_tables.h).
 */
#include <stdint.h>

#include "data/lob_tables.h"
#include "object/lob.h"
#include "object/object.h"

#define KIND_DEBRIS 0x9B
#define LOB_LIFT_HIGH 0xF0              /* it first rises 16 pixels */
#define LOB_RISE ((int16_t)0xFB80)
#define LOB_PULL 0x24

/*
 * @routine 07DC:231 StepLobArc
 * @routine 0D5E:3FD StepLobArcB
 * WHAT IT DOES: In the air: plays its list, gains $24 of Y speed and moves.
 */
static void step_lob_arc(unsigned slot, ObjectOverlay overlay)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, lob_list(overlay));
    o->vy = (int16_t)(o->vy + LOB_PULL);
    object_apply_velocity(slot);
}

/*
 * @routine 07DC:1E6 StartLobTowardPlayer
 * @routine 0D5E:3B2 StartLobTowardPlayerB
 * WHAT IT DOES: In state 0 loads its record, rises 16 pixels and throws itself on an arc toward the player: its X speed by his
 * distance in steps of 32 pixels, its Y speed -$480, turned round in X when he is on its left. Later it is in the air.
 */
void object_lob(unsigned slot, ObjectOverlay overlay)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        step_lob_arc(slot, overlay);
        return;
    }
    (void)object_load_record(slot);
    o->vy = (int16_t)(LOB_LIFT_HIGH << 8);      /* every creator emptied the slot first (object_clear in place_object / object_find_free): vy low byte 0 */
    object_apply_velocity_y(slot);
    o->vx = lob_speed(overlay, object_distance_x(slot).distance >> 5);
    o->vy = LOB_RISE;
    if (object_side_of_player(slot) & 0x01u)
        object_negate_velocity_x(slot);
}

/*
 * @routine 07DC:250 FallAnimatedThenBecomeKind9B
 * @routine 0D5E:41C FlyArcThenKind9B0D5E
 * WHAT IT DOES: In state 0 loads its record, its X speed turned round when the player is on its left. Later counts its wait down
 * and at 0 becomes debris (kind $9B); until then plays the list its pick names and falls.
 */
void object_faller(unsigned slot, ObjectOverlay overlay)
{
    Object *o = &g.objects[slot];
    Faller *f = OBJECT_OWN(Faller, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        if (object_side_of_player(slot) & 0x01u)
            object_negate_velocity_x(slot);
        return;
    }
    if (--f->wait == 0) {
        o->kind = KIND_DEBRIS;
        o->state = 0;
        return;
    }
    (void)object_play_list(slot, lob_fall_list(overlay, f->list));
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}
