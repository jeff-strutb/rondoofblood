/*
 * stage10.c: stage 10's object overlay (the record's sector 1019 set, loaded by scene $42): the dispatch by kind of its table at
 * $AB77 (kinds $01 to $4A), which names the same common objects as stage 9's (the same bytes but for the per-overlay table operands,
 * which the overlay's places give), the gate, the stage objects that wait for a hit, and the stage's own kinds. A kind past the table's
 * last entry stops the run with a message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/stage10.h"
#include "object/stage10_g1.h"
#include "object/stage10_g2.h"
#include "object/stage10_g3.h"
#include "object/stage10_g4.h"
#include "object/stage2.h"
#include "system/dev_state.h"

#define STAGE10_LAST_KIND 0x4Au            /* the table at $AB77 has 74 entries, kinds $01 to $4A */

/*
 * @routine 1019:313 DispatchByKind1019 (the table is at $AB77; kind 0 does nothing; the same bytes as 0EB9:313)
 * WHAT IT DOES: Sends an object to the code its kind names (the overlay's table holds one address per kind, kind 1 first).
 * WAITS: no.
 */
static void dispatch(unsigned slot)
{
    /*
     * The table is indexed by the kind less one, doubled in a byte (reference dispatch_by_kind, object_dispatch.c: `second = first - 1;
     * third = second << 1` in a uint8_t): a kind from $81 on goes round to the table's start again (the original's wrap). The table at $AB77 has the entries for kinds $01 to $4A (74 words
     * on the disc, sector $1019 at $AB77: $A329 .. $BE20); the two words past them are $0060 and $0100, which name no code in the overlay.
     */
    unsigned kind = g.objects[slot].kind;
    unsigned entry = kind == 0 ? 0 : ((kind - 1u) & 0x7Fu) + 1u;

    if (entry > STAGE10_LAST_KIND) {
        fprintf(stderr, "rondo: stage10 dispatch: object kind $%02X reads table entry %u, past the last (%u)\n", kind, entry,
                (unsigned)STAGE10_LAST_KIND);
        exit(1);
    }

    switch (entry) {
    case 0x00: break;
    /* the common objects, as stage 9's */
    case 0x01: item_step_release_on_hit(slot); break;
    case 0x02: object_clear(slot); break;
    case 0x03: item_hurt_check_then_jump_by_state(slot, stage1_item_effect); break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x17: stage2_kind_17(slot); break;   /* @routine 101A:01D TilePieceObject101A: stage 2's, byte for byte but for its tables */
    case 0x1A: item_start_thrown(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x1F: item_score_marker(slot); break;
    case 0x19: object_kind_19(slot); break;   /* the stage's gate (the stage overlay's code at $99BB) */
    /* the stage objects that wait for a hit: the stage overlay's code at $8AA4 and $8AFC, stage 2's bytes */
    case 0x21: stage2_kind_27(slot); break;
    case 0x22: stage2_kind_28(slot); break;
    /* the overlay's empty handler (the table names $AC0B, an RTS) */
    case 0x14: case 0x15: case 0x16: case 0x18:
        break;
    case 0x20: stage10_kind_20(slot); break;
    case 0x26: stage10_kind_26(slot); break;
    case 0x2A: stage10_kind_2a(slot); break;
    case 0x3B: stage10_kind_3b(slot); break;
    case 0x23: stage10_kind_23(slot); break;
    case 0x24: stage10_kind_24(slot); break;
    case 0x25: stage10_kind_25(slot); break;
    case 0x27: stage10_kind_27(slot); break;
    case 0x28: stage10_kind_28(slot); break;
    case 0x2C: stage10_kind_2c(slot); break;
    case 0x2D: stage10_kind_2d(slot); break;
    case 0x2E: stage10_kind_2e(slot); break;
    case 0x2F: stage10_kind_2f(slot); break;
    case 0x30: stage10_kind_30(slot); break;
    case 0x31: stage10_kind_31(slot); break;   /* also $B1, the pieces $32 starts */
    case 0x32: stage10_kind_32(slot); break;
    case 0x33: stage10_kind_33(slot); break;   /* also $B3, the pieces $34 starts */
    case 0x34: stage10_kind_34(slot); break;
    case 0x36: stage10_kind_36(slot); break;
    case 0x37: stage10_kind_37(slot); break;
    case 0x41: stage10_kind_41(slot); break;   /* also $C1 */
    case 0x42: stage10_kind_42(slot); break;   /* also $C2 */
    case 0x43: stage10_kind_43(slot); break;   /* also $C3 */
    case 0x44: stage10_kind_44(slot); break;
    case 0x45: stage10_kind_45(slot); break;
    case 0x48: stage10_kind_48(slot); break;
    case 0x49: stage10_kind_49(slot); break;
    case 0x4A: stage10_kind_4a(slot); break;
    case 0x38: stage10_kind_38(slot); break;
    case 0x39: stage10_kind_39(slot); break;
    case 0x3A: stage10_kind_3a(slot); break;
    case 0x3C: stage10_kind_3c(slot); break;
    case 0x3D: stage10_kind_3d(slot); break;
    case 0x3E: stage10_kind_3e(slot); break;
    case 0x3F: stage10_kind_3f(slot); break;
    case 0x40: stage10_kind_40(slot); break;
    case 0x29: stage10_kind_29(slot); break;
    case 0x2B: stage10_kind_2b(slot); break;   /* and its woken kind $AB */
    case 0x35: stage10_kind_35(slot); break;
    case 0x46: stage10_kind_46(slot); break;
    case 0x47: stage10_kind_47(slot); break;
    }
}

const ObjectStage stage10_objects = { OBJECT_TABLES_STAGE10, dispatch };
STATE_TARGET(stage10_objects);
