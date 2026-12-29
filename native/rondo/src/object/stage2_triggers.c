/*
 * stage2_triggers.c: the stage objects that wait for a hit (the record's StageTriggerObject, 050E:2A4, and StageTriggerObjectB,
 * 092E:2FC, in the stage overlay's own bank): kinds $27 and $28 of stage 2's dispatch. They take their numbers from their record and
 * start a step of the stage when hit.
 */
#include "object/object.h"
#include "object/stage2.h"
#include "world/world.h"

#define RECORD_FLAG 0x80u               /* set in the hit box byte after the record is loaded */
#define NUMBER_MASK_A 0x0Fu
#define NUMBER_MASK_B 0x1Fu
#define TWO_BITS 0x03u
#define HIT_LIMIT 5u
#define STEP_TO_RUN 2u

/* The triggers' own state (stage2.h's Stage2Trigger). */
#define TRIGGER_NUMBER(o) (OBJECT_OWN(Stage2Trigger, o)->number)
#define TRIGGER_ANGLE(o) (OBJECT_OWN(Stage2Trigger, o)->angle)
#define TRIGGER_COUNT(o) (OBJECT_OWN(Stage2Trigger, o)->count)

/*
 * WHAT IT DOES: The first frame of both triggers: the record is loaded, the hit box byte has $80 added, the number is the start
 * argument's low bits (TRIGGER_NUMBER), its angle (TRIGGER_ANGLE) the two bits three ROLs of it bring to the bottom (the carry of the hit box add
 * going in), and, for the first trigger, its count (TRIGGER_COUNT) the two bits two ROLs further on.
 */
static void load_trigger(unsigned slot, uint8_t number_mask, bool takes_count)
{
    Object *o = &g.objects[slot];
    object_load_record(slot);
    /* The original added $80 to the byte; the records of kinds $27 and $28 (the stage's object records 39 and 40) have the byte $01,
       bit 7 clear, so the add sets bit 7 and has no carry. */
    o->hitbox_on |= RECORD_FLAG;
    TRIGGER_NUMBER(o) = (uint8_t)(o->start_arg & number_mask);
    /* The original rotates the start argument left through the carry (the hit box add's, in) three times and takes the low two bits,
       then twice more and takes them again. With the argument's bits b7..b0 and the carry in c, each rotation shifts the byte left,
       puts the carry in at bit 0 and takes the old bit 7 as the new carry: after three rotations the byte is b4 b3 b2 b1 b0 c b7 b6
       (carry now b5), so its low two bits are b7 b6 (the angle); two more give b2 b1 b0 c b7 b6 b5 b4 (the carry b4 having gone in
       at bit 0 of the fifth), so the low two bits are b5 b4 (the count). The carry in sits at bit 2 after three rotations and at
       bit 4 after five, above the bits taken: the angle is the argument's bits 7 and 6 and the count its bits 5 and 4. */
    TRIGGER_ANGLE(o) = (uint8_t)((o->start_arg >> 6) & TWO_BITS);
    if (!takes_count)
        return;
    TRIGGER_COUNT(o) = (uint8_t)((o->start_arg >> 4) & TWO_BITS);
}

/* A hit under five, with a number: the stage's two numbers are handed over and a step started.
   @routine 092E:2D1 ClearHitsTaken */
static bool hit_to_start(Object *o)
{
    if (o->hit_taken == 0 || o->hit_taken >= HIT_LIMIT) {
        o->hit_taken = 0;
        return false;
    }
    g.section_entry = TRIGGER_NUMBER(o);
    g.entrance_kind = TRIGGER_ANGLE(o);
    return true;
}

/*
 * @routine 050E:2A4 StageTriggerObject
 * WHAT IT DOES: A stage object started by a hit. Its first frame loads its record and keeps the record's byte split in three (a
 * number, an angle and a count); every later frame, when the pad override its count names allows, a hit under five hands its two
 * numbers to the stage (section_entry and entrance_kind) and starts sub-step 2 with the route byte 1.
 * WAITS: no.
 */
void stage2_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        load_trigger(slot, NUMBER_MASK_A, true);
        return;
    }
    o->invuln_timer = 0;
    if (g.pad_overrides[TRIGGER_COUNT(o) & 0x03u] == 0 || world_leads_on(TRIGGER_NUMBER(o))) {
        o->hit_taken = 0;
        return;
    }
    if (!hit_to_start(o))
        return;
    g.exit_route = exit_route_door(0);
    g.sub_step = STEP_TO_RUN;
}

/*
 * @routine 092E:2FC StageTriggerObjectB
 * WHAT IT DOES: The sibling for a five-bit number (no count): later, with a negative start argument it waits for the door
 * (door_ready); when the player may leave the top it does nothing; a hit under five hands the numbers over, starts sub-step 2 with
 * the route byte 0 and stops the player's speed.
 * WAITS: no.
 */
void stage2_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        load_trigger(slot, NUMBER_MASK_B, false);
        return;
    }
    o->invuln_timer = 0;
    if (((o->start_arg & 0x80u) != 0 && g.door_ready == 0) || world_leads_on(TRIGGER_NUMBER(o))) {
        o->hit_taken = 0;
        return;
    }
    if (g.may_leave_top == 1)
        return;
    if (!hit_to_start(o))
        return;
    g.exit_route = EXIT_ROUTE_NONE;
    g.sub_step = STEP_TO_RUN;
    the_player()->vx = 0;
}
