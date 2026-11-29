/*
 * Stage 04's objects, run C00E.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage04_objects_i.h"
#include "calls_b.h"

/*
 * @routine 07DD:00E FallStep07DE
 * @run 71:C00E
 * WHAT IT DOES: Falls without the speed limit and moves.
 * HOW: ApplyGravityUnlimited and a tail jump to ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallStep07DE(uint8_t slot)
{
    (void)gravity_unlimited(slot, 0xC011);
    (void)ApplyVelocity(slot);
}

void abi_FallStep07DE(void)
{
    FallStep07DE(cpu.x);
}
