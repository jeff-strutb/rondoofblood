/*
 * stage7.c: stage 7's object overlay (the record's sector 0BF9 set): the dispatch by kind of its table at $AB3A, which names the
 * same common objects as the other stages (the candle, the things an enemy drops, the debris, the thrown item, the score marker),
 * the gate, the stage objects that wait for a hit, and the stage's own kinds. A kind past the table's last entry (kind $52) has
 * no meaning: it stops the game with a message. The stage's own kinds are in the files stage7_*.c, one case each.
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"
#include "object/gate.h"
#include "object/stage2.h"
#include "object/stage7.h"
#include "object/tile_piece.h"
#include "system/dev_state.h"

/*
 * @routine 0BF9:313 DispatchByKind0BF9 (the table is at $AB3A; kind 0 does nothing)
 * WHAT IT DOES: Sends an object to the code its kind names (the overlay's table holds one address per kind, kind 1 first).
 * WAITS: no.
 */
static void dispatch(unsigned slot)
{
    /* the table is indexed by the kind less one, doubled in a byte (reference dispatch_by_kind, object_dispatch.c:1194-1196): a
       kind from $81 on goes round to the table's start again, which the stage uses (its chain's shot is kind $C2, entry $42) */
    unsigned kind = g.objects[slot].kind;
    unsigned entry = kind == 0 ? 0 : ((kind - 1u) & 0x7Fu) + 1u;

    switch (entry) {
    case 0x00: break;
    /* the common objects, as the other stages' */
    case 0x01: item_step_release_on_hit(slot); break;
    case 0x02: object_clear(slot); break;
    case 0x03: item_hurt_check_then_jump_by_state(slot, stage1_item_effect); break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x1A: item_start_thrown(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x1F: item_score_marker(slot); break;
    /* the stage objects that wait for a hit (stage 2's code: the same bytes) */
    case 0x22: stage2_kind_27(slot); break;
    case 0x24: stage2_kind_28(slot); break;
    case 0x25: stage2_kind_28(slot); break;
    /* the stage's gate */
    case 0x19: object_kind_19(slot); break;
    /* the stage's own kinds */
    case 0x21: stage7_kind_21(slot); break;
    case 0x26: stage7_kind_26(slot); break;
    case 0x27: stage7_kind_27(slot); break;
    case 0x28: stage7_kind_28(slot); break;
    case 0x29: stage7_kind_29(slot); break;
    case 0x2A: stage7_kind_2a(slot); break;
    case 0x2B: stage7_kind_2b(slot); break;
    case 0x2C: stage7_kind_2c(slot); break;
    case 0x2D: stage7_kind_2d(slot); break;
    case 0x2E: stage7_kind_2e(slot); break;
    case 0x33: stage7_kind_33(slot); break;
    case 0x34: stage7_kind_34(slot); break;
    case 0x35: stage7_kind_35(slot); break;
    case 0x36: stage7_kind_36(slot); break;
    case 0x37: stage7_kind_37(slot); break;
    case 0x38: stage7_kind_38(slot); break;
    case 0x39: stage7_kind_39(slot); break;
    case 0x3A: stage7_kind_3a(slot); break;
    case 0x3B: stage7_kind_3b(slot); break;
    case 0x3C: stage7_kind_3c(slot); break;
    case 0x3D: stage7_kind_3d(slot); break;
    case 0x3E: stage7_kind_3e(slot); break;
    case 0x3F: stage7_kind_3f(slot); break;
    case 0x40: stage7_kind_40(slot); break;
    case 0x41: stage7_kind_41(slot); break;
    case 0x42: stage7_kind_42(slot); break;
    case 0x46: stage7_kind_46(slot); break;
    case 0x47: stage7_kind_47(slot); break;
    case 0x17: tile_piece_with_debris(slot); break;
    case 0x20: stage7_kind_20(slot); break;
    case 0x23: stage7_kind_23(slot); break;
    case 0x2F: stage7_kind_2f(slot); break;
    case 0x30: stage7_kind_30(slot); break;
    case 0x31: stage7_kind_31(slot); break;
    case 0x32: stage7_kind_32(slot); break;
    case 0x43: stage7_kind_43(slot); break;
    case 0x44: stage7_kind_44(slot); break;
    case 0x45: stage7_kind_45(slot); break;
    case 0x48: stage7_kind_48(slot); break;
    case 0x49: stage7_kind_49(slot); break;
    case 0x4C: stage7_kind_4c(slot); break;
    case 0x4D: stage7_kind_4d(slot); break;
    case 0x4E: stage7_kind_4e(slot); break;
    case 0x4F: stage7_kind_4f(slot); break;
    case 0x50: stage7_kind_50(slot); break;
    case 0x51: stage7_kind_51(slot); break;
    case 0x52: stage7_kind_52(slot); break;
    /* the overlay's empty handlers (the table names $ABE7, and $D083 for kind $4A: each a bare return) */
    case 0x14: case 0x15: case 0x16: case 0x18: case 0x4A: case 0x4B:
        break;
    default:
        fprintf(stderr, "rondo: object kind $%02X is past the end of stage 7's kind table (its last kind is $52)\n",
                (unsigned)g.objects[slot].kind);
        exit(1);
    }
}

const ObjectStage stage7_objects = { OBJECT_TABLES_STAGE7, dispatch };
STATE_TARGET(stage7_objects);
