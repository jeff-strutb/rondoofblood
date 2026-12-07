/*
 * stage_hits.c: the hit handlers of the stage overlay's table (024F:543 to 024F:5A9), and the lookup the hit test uses.
 * The first two (store, report) are in hit.c; these are the attack reports of src/rondo/object/stage_attack.c and the
 * entry into the tail of HitReportHandler (hit_take).
 */
#include "data/object_tables.h"
#include "object/object.h"

#define SIDE_NONE_REPORTED 2u           /* side 2: the attack reports nothing */

/* An attack object: which side its hit report counts, 1 or 2 (OBJ_ATTACK_SIDE). */
#define ATTACK_SIDE(o) (object_hit_own(o)->strike_report)

/* The end the report routines share (024F:564): the side is stored as the attack's report byte; side 2 stops there, any
   other reports the hit as HitReportHandler does. */
static void report_side(unsigned object, unsigned hit, uint8_t side, const HitSpot *spot)
{
    ATTACK_SIDE(&g.objects[hit]) = side;
    if (side != SIDE_NONE_REPORTED)
        hit_report_handler(object, hit, spot);
}

/*
 * @routine 024F:55B StageHitReportLow
 * @routine 0720:076 ReportHitUnlessTwo (and 0720:099 HitKindFromBit1's tail: the side stored, 2 reports nothing)
 * WHAT IT DOES: Records an attack's hit: the side from the object's pace bit 0, plus one, into the attack's side byte; unless it
 * is 2, the hit is reported (the stage hit report kept and the attack's power taken as the object's hit).
 * WAITS: no.
 */
static void hit_report_low(unsigned object, unsigned hit, const HitSpot *spot)
{
    report_side(object, hit, (uint8_t)((g.objects[object].pace & 0x01) + 1), spot);
}

/*
 * @routine 024F:587 StageHitReportHigh
 * @routine 0720:099 HitKindFromBit1
 * WHAT IT DOES: As StageHitReportLow with the side from the object's pace bit 1.
 * WAITS: no.
 */
static void hit_report_high(unsigned object, unsigned hit, const HitSpot *spot)
{
    report_side(object, hit, (uint8_t)(((g.objects[object].pace & 0x02) >> 1) + 1), spot);
}

/*
 * @routine 024F:593 StageHitReportTop
 * @routine 05C0:0A5 HitKindFromBit7
 * WHAT IT DOES: As StageHitReportLow with the side from the object's pace bit 7; side 2 gives the attack power 5, and the
 * hit is reported all the same.
 * WAITS: no.
 */
static void hit_report_top(unsigned object, unsigned hit, const HitSpot *spot)
{
    uint8_t side = (uint8_t)((g.objects[object].pace >> 7) + 1);

    ATTACK_SIDE(&g.objects[hit]) = side;
    if (side == SIDE_NONE_REPORTED)
        HIT_KIND(&g.objects[hit]) = 5;
    hit_report_handler(object, hit, spot);
}

/*
 * @routine 0E00:092 StoreHitFromTable
 * @routine 024F:580 (the entry into the last two statements of HitReportHandler, 024F:568: reference object/hit_test.c:99-100,
 * `a = work_n[y]; hit_taken[x] = a`; the reference has no routine of its own for the address)
 * WHAT IT DOES: The hit slot's power becomes the object's hit.
 * WAITS: no.
 */
static void hit_take(unsigned object, unsigned hit, const HitSpot *spot)
{
    (void)spot;
    g.objects[object].hit_taken = HIT_KIND(&g.objects[hit]);
}

/* The handler stage 1's overlay table names for a hit kind (the hitting slot's HIT_KIND); NULL when it names none. */
HitHandler stage_hit_handler(uint8_t kind)
{
    switch (hit_handler_kind(kind)) {
    case HIT_HANDLER_STORE: return hit_store_handler;
    case HIT_HANDLER_REPORT: return hit_report_handler;
    case HIT_HANDLER_REPORT_LOW: return hit_report_low;
    case HIT_HANDLER_TAKE: return hit_take;
    case HIT_HANDLER_REPORT_HIGH: return hit_report_high;
    case HIT_HANDLER_REPORT_TOP: return hit_report_top;
    case HIT_HANDLER_NONE: break;
    }
    return 0;
}

/*
 * @routine 024F:3F8 HitTestAllObjects
 * WHAT IT DOES: One frame of hit testing for the stage the stage overlay is: places the hitboxes and tests the objects, with
 * the overlay's table of hit handlers (stage_hit_handler).
 * WAITS: no.
 */
WaitRun objects_hit_tests(void)
{
    hit_test_all(stage_hit_handler);
    return WAIT_DONE;
}
