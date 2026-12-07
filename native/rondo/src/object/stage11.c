/*
 * stage11.c: stage 11's object overlay (the record's sector 1179 set): the dispatch by kind of its table at $AB77 (kinds $01 to $40),
 * which names the same common objects as stages 9 and 10 (the same bytes but for the per-overlay table operands, which the overlay's
 * places give), the gate, the stage objects that wait for a hit, and the stage's own kinds. A kind past the table's last entry stops
 * the run with a message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/stage11.h"
#include "object/stage11_more.h"
#include "object/stage2.h"
#include "object/stage4_a.h"
#include "system/dev_state.h"

#define STAGE11_LAST_KIND 0x40u            /* the table at $AB77 has 64 entries, kinds $01 to $40 */

/*
 * @routine 1179:313 DispatchByKind1179 (the table is at $AB77: kinds $01 to $40; kind 0 does nothing; the same code as 1019:313)
 * WHAT IT DOES: Sends an object to the code its kind names (the overlay's table holds one address per kind, kind 1 first).
 * WAITS: no.
 */
static void dispatch(unsigned slot)
{
    /* the table is indexed by the kind less one, doubled in a byte: a kind from $81 on goes round to the table's start again */
    unsigned kind = g.objects[slot].kind;
    unsigned entry = kind == 0 ? 0 : ((kind - 1u) & 0x7Fu) + 1u;

    /* The table has the entries for kinds $01 to $40 (64 words on the disc, sector $1179 at $AB77: $A329 .. $AEFC); it ends at $ABF7, where
       the overlay's empty handler (an RTS) begins, and the words past it ($A960, $1804) are that code's bytes, not handlers. */
    if (entry > STAGE11_LAST_KIND) {
        fprintf(stderr, "rondo: stage11 dispatch: object kind $%02X reads table entry %u, past the last (%u)\n", kind, entry,
                (unsigned)STAGE11_LAST_KIND);
        exit(1);
    }

    switch (entry) {
    case 0x00: break;
    /* the common objects, as stages 9 and 10's */
    case 0x01: item_step_release_on_hit(slot); break;
    case 0x02: object_clear(slot); break;
    case 0x03: item_hurt_check_then_jump_by_state(slot, stage1_item_effect); break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x17: stage2_kind_17(slot); break;   /* @routine 117A:01D TilePieceObject117A: stage 2's, byte for byte but for its tables */
    case 0x1A: item_start_thrown(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x1F: item_score_marker(slot); break;
    case 0x19: object_kind_19(slot); break;   /* the stage's gate (the stage overlay's code at $99BB) */
    /* the stage objects that wait for a hit: the stage overlay's code at $8AA4 and $8AFC, stage 2's bytes */
    case 0x21: stage2_kind_27(slot); break;
    case 0x22: stage2_kind_28(slot); break;
    /* the overlay's empty handler */
    case 0x14: case 0x15: case 0x16: case 0x18:
        break;
    /* the stage's own kinds */
    case 0x20: stage11_kind_20(slot); break;
    case 0x23: stage11_kind_23(slot); break;
    case 0x24: stage11_kind_24(slot); break;
    case 0x25: stage11_kind_25(slot); break;
    case 0x26: stage11_kind_26(slot); break;
    case 0x28: stage11_kind_28(slot); break;
    case 0x29: stage11_kind_29(slot); break;
    case 0x2B: stage11_kind_2b(slot); break;
    case 0x2F: stage11_kind_2f(slot); break;
    case 0x31: stage11_kind_31(slot); break;
    case 0x32: stage11_kind_32(slot); break;
    case 0x33: stage11_kind_33(slot); break;
    case 0x34: stage11_kind_34(slot); break;
    case 0x35: stage11_kind_35(slot); break;
    case 0x38: stage11_kind_38(slot); break;
    case 0x3A: stage11_kind_3a(slot); break;
    case 0x3C: stage11_kind_3c(slot); break;
    case 0x3E: stage11_kind_3e(slot); break;
    case 0x27: stage11_kind_27(slot); break;
    case 0x2A: stage11_kind_2a(slot); break;
    case 0x2C: stage11_kind_2c(slot); break;
    case 0x2D: stage11_kind_2d(slot); break;
    case 0x2E: stage11_kind_2e(slot); break;
    case 0x30: stage11_kind_30(slot); break;
    case 0x36: stage11_kind_36(slot); break;
    case 0x37: stage11_kind_37(slot); break;
    case 0x39: stage11_kind_39(slot); break;
    case 0x3B: stage11_kind_3b(slot); break;
    case 0x3D: stage11_kind_3d(slot); break;
    case 0x3F: stage11_kind_3f(slot); break;
    case 0x40: stage11_kind_40(slot); break;
    }
}

const ObjectStage stage11_objects = { OBJECT_TABLES_STAGE11, dispatch };
STATE_TARGET(stage11_objects);
