/*
 * maria_objects_run.c: the frame's run of Maria's objects: her companions in slots 1 and 2 (maria_objects_slots.c), then the
 * object of each of slots 3 to 15 by its kind (the original's table of 25 kinds, MariaObjectHandlers).
 *
 * Kinds, by what the kind byte holds: 0 none, 1 her attack, 2 a walker, 3 item 3, 4 item 4, 5 item 5, 6 item 6, 7 item 7's part,
 * 8 item 8, 9 the pieces of kind 9, 10 the object of her sequence, 11 and 15 to 19 and 22 the other crash and effect objects,
 * 12 item 4's second object, 13 and 14 the crashes, 20 item 6's pieces, 21 crash 0's pieces, 23 and 24 item 6's last pieces.
 */
#include "player/maria_d4.h"
#include "player/maria_e2.h"
#include "player/maria_kinds.h"
#include "player/maria_objects_internal.h"
#include "system/fault.h"

enum { MARIA_OBJECT_KINDS = 25 };       /* the words of MariaObjectHandlers */

/*
 * @routine 01E1:731 MariaRunObjectSlot
 * WHAT IT DOES: Runs one object: g.richter_object its slot, then the handler its kind selects (kind 0 does nothing; the record's
 * table has no word for a kind past 24).
 * WAITS: no.
 */
static void run_object_slot(unsigned slot)
{
    g.richter_object = (uint8_t)slot;
    switch (g.objects[slot].kind) {
    case 1: maria_attack_object(slot); break;
    case 2: maria_kind2(slot); break;
    case 3: maria_item3(slot); break;
    case 4: maria_item4_object(slot); break;
    case 5: maria_item5(slot); break;
    case 6: maria_item6(slot); break;
    case 7: maria_item7_part(slot); break;
    case 8: maria_item8(slot); break;
    case 9: maria_object_kind9(slot); break;
    case 10: maria_sequence_object(slot); break;
    case 11: maria_kind11(slot); break;
    case 12: maria_item4_extra(slot); break;
    case 13: maria_crash0_object(slot); break;
    case 14: maria_crash1_object(slot); break;
    case 15: maria_kind15(slot); break;
    case 16: maria_kind16(slot); break;
    case 17: maria_kind17(slot); break;
    case 18: maria_kind18(slot); break;
    case 19: maria_kind19(slot); break;
    case 20: maria_item6_piece(slot); break;
    case 21: maria_crash0_piece(slot); break;
    case 22: maria_kind22(slot); break;
    case 23: maria_kind23(slot); break;
    case 24: maria_kind24(slot); break;
    case 0:                                             /* the table's word is MariaObjectSlot ($C703): nothing */
        break;
    default:
        /* MariaObjectHandlers ($C73B, read from the disc) has 25 words, kind 0 ($C703, MariaObjectSlot) to kind 24 ($DD13); what
           follows ($E420, $7CC4) is not entries: a kind from 25 on has no routine in the original */
        fault("maria_run_object_slot", "kind", g.objects[slot].kind, MARIA_OBJECT_KINDS);
        break;
    }
}

/*
 * @routine 01E1:724 MariaRunObjects
 * WHAT IT DOES: A frame of her objects: her companions in slots 1 and 2, then the objects of slots 3 to 15.
 * WAITS: no.
 */
WaitRun maria_run_objects(void)
{
    unsigned slot;

    maria_run_companions();
    for (slot = MARIA_FIRST_OBJECT_SLOT; slot != MARIA_OBJECTS_END; slot++)
        run_object_slot(slot);
    return WAIT_DONE;
}
