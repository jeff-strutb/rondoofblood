/*
 * stage4.c: stage 4's objects: the dispatch by kind, which names the same common objects as stages 1 and 2 (the candle, the
 * things an enemy drops, the debris, the thrown item, the score marker), the stage objects that wait for a hit, and the stage's
 * own kinds.
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"
#include "object/stage2.h"
#include "object/stage4.h"
#include "object/stage4_s2.h"
#include "object/gate.h"
#include "object/stage4_s3.h"
#include "object/stage4_s4.h"
#include "object/stage4_a.h"
#include "system/dev_state.h"

/*
 * @routine 07D9:313 DispatchByKind07D9 (kind 0 does nothing)
 * WHAT IT DOES: Sends an object to the code its kind names. The original's table has 77 entries, one for each of the
 * kinds 1 to $4D, and ends where the code of the empty handler begins. The table is indexed by the kind less one, doubled in a
 * byte, so a kind from $81 on goes round to the table's start again: the stage's object stream starts kinds $BA, $BC, $C2, $C6 and
 * $CB, which are the kinds $3A, $3C, $42, $46 and $4B here.
 * WAITS: no.
 */
static void dispatch(unsigned slot)
{
    unsigned kind = g.objects[slot].kind;
    unsigned entry = kind == 0 ? 0 : ((kind - 1u) & 0x7Fu) + 1u;

    switch (entry) {
    case 0x00: break;
    /* the common objects, as stage 1's and 2's */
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
    /* the stage's first group of kinds */
    case 0x20: stage4_kind_20(slot); break;
    case 0x21: stage4_kind_21(slot); break;
    case 0x22: stage4_kind_22(slot); break;
    case 0x3E: stage4_kind_3e(slot); break;
    case 0x3F: stage4_kind_3f(slot); break;
    case 0x42: stage4_kind_42(slot); break;
    case 0x44: stage4_kind_44(slot); break;
    case 0x45: stage4_kind_45(slot); break;
    case 0x47: stage4_kind_47(slot); break;
    case 0x48: stage4_kind_48(slot); break;
    case 0x49: stage4_kind_49(slot); break;
    case 0x4A: stage4_kind_4a(slot); break;
    case 0x4D: stage4_kind_4d(slot); break;
    /* the stage objects that wait for a hit (stage 2's code: the same bytes) */
    case 0x36: stage2_kind_27(slot); break;
    case 0x43: case 0x4C: stage2_kind_28(slot); break;
    /* the second group of the stage's kinds */
    case 0x23: stage4_kind_23(slot); break;
    case 0x24: stage4_kind_24(slot); break;
    case 0x25: stage4_kind_25(slot); break;
    case 0x26: stage4_kind_26(slot); break;
    case 0x27: stage4_kind_27(slot); break;
    case 0x28: stage4_kind_28(slot); break;
    case 0x29: stage4_kind_29(slot); break;
    case 0x2A: stage4_kind_2a(slot); break;
    case 0x2B: stage4_kind_2b(slot); break;
    case 0x2C: stage4_kind_2c(slot); break;
    case 0x30: stage4_kind_30(slot); break;
    case 0x31: stage4_kind_31(slot); break;
    case 0x33: stage4_kind_33(slot); break;
    /* the ghost and ghoul, the bat, the bone, the chain */
    case 0x2D: stage4_kind_2d(slot); break;
    case 0x2E: stage4_kind_2e(slot); break;
    case 0x2F: stage4_kind_2f(slot); break;
    case 0x34: stage4_kind_34(slot); break;
    case 0x35: stage4_kind_35(slot); break;
    case 0x37: stage4_kind_37(slot); break;
    /* the stage's gate, as stage 1's and 2's (the same code) */
    case 0x19: object_kind_19(slot); break;
    case 0x17: stage2_kind_17(slot); break;   /* @routine 07DA:01D: stage 2's TilePieceObject051A, byte for byte but for its tables */
    /* the last group of the stage's kinds */
    case 0x32: stage4_kind_32(slot); break;
    case 0x38: stage4_kind_38(slot); break;
    case 0x39: stage4_kind_39(slot); break;
    case 0x3A: stage4_kind_3a(slot); break;
    case 0x3C: stage4_kind_3c(slot); break;
    case 0x3D: stage4_kind_3d(slot); break;
    case 0x40: stage4_kind_40(slot); break;
    case 0x46: stage4_kind_46(slot); break;
    case 0x4B: stage4_kind_4b(slot); break;
    /* the kinds that do nothing (kind $3B's entry is its own RTS; the others name the overlay's empty handler) */
    case 0x3B:
    case 0x14: case 0x15: case 0x16: case 0x18: case 0x41:
        break;
    /* The original's table ends at entry 0x4D (77 entries); a kind whose wrapped entry is 0x4E to 0x80 indexes code bytes past the
     * table there, so the original has no handler for it. The stage's stream starts no such kind. */
    default:
        fprintf(stderr, "rondo: DispatchByKind07D9: object kind 0x%02X (table entry 0x%02X) is past the table's last entry 0x4D\n",
                kind, entry);
        exit(1);
    }
}

const ObjectStage stage4_objects = { OBJECT_TABLES_STAGE4, dispatch };
STATE_TARGET(stage4_objects);
