/*
 * stage9.c: stage 9's object overlay (the record's sector 0EB9 set, loaded by scene $3C): the dispatch by kind of its table at
 * $AB77, which names the same common objects as the other stages (the candle, the things an enemy drops, the debris, the thrown
 * item, the score marker, the tile piece), the gate, the stage objects that wait for a hit, and the stage's own kinds. A kind not
 * converted yet prints its number once on stderr and does nothing. The stage's own kinds are added in stage9_*.c, one case each.
 */
#include <stdio.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage2s.h"
#include "object/stage9.h"
#include "system/dev_state.h"

#define KINDS 256u

static void unconverted(unsigned slot)
{
    static uint8_t said[KINDS];
    uint8_t kind = g.objects[slot].kind;

    if (!said[kind]) {
        said[kind] = 1;
        fprintf(stderr, "rondo: object kind $%02X is not converted yet (stage 9's dispatch): a stand-in does nothing\n", kind);
    }
}

/*
 * @routine 0EB9:313 DispatchByKind0EB9 (the table is at $AB77; kind 0 does nothing)
 * WHAT IT DOES: Sends an object to the code its kind names (the overlay's table holds one address per kind, kind 1 first).
 * WAITS: no.
 */
static void dispatch(unsigned slot)
{
    /* the table is indexed by the kind less one, doubled in a byte: a kind from $81 on goes round to the table's start again */
    unsigned kind = g.objects[slot].kind;
    unsigned entry = kind == 0 ? 0 : ((kind - 1u) & 0x7Fu) + 1u;

    switch (entry) {
    case 0x00: break;
    /* the common objects, as the other stages' (the same code in this copy) */
    case 0x01: item_step_release_on_hit(slot); break;
    case 0x02: object_clear(slot); break;
    case 0x03: item_hurt_check_then_jump_by_state(slot, stage1_item_effect); break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x17: stage2_kind_17(slot); break;   /* @routine 0EBA:01D TilePieceObject0EBA: stage 2's, byte for byte but for its tables */
    case 0x1A: item_start_thrown(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x1F: item_score_marker(slot); break;
    /* the stage's gate (the stage overlay's code at $99BB) */
    case 0x19: object_kind_19(slot); break;
    /* the stage objects that wait for a hit: the stage overlay's code at $8AA4 and $8AFC, stage 2's bytes */
    case 0x26: stage2_kind_27(slot); break;
    case 0x25: case 0x3C: case 0x51: stage2_kind_28(slot); break;
    /* the overlay's empty handlers (the table names $AC4F, $B152 and $B153, each an RTS) */
    case 0x14: case 0x15: case 0x16: case 0x18: case 0x4C: case 0x4D:
        break;
    case 0x20: stage2s_kind_20(slot); break;  /* @routine 0EBB:22B LoadFrameByArgSet6_0EBB: stage 2 secret's $20, the same */
    case 0x21: stage9_kind_21(slot); break;
    case 0x22: stage9_kind_22(slot); break;
    case 0x23: stage9_kind_23(slot); break;
    case 0x24: stage9_kind_24(slot); break;
    case 0x43: stage9_kind_43(slot); break;
    case 0x47: stage9_kind_47(slot); break;
    case 0x27: stage9_kind_27(slot); break;
    case 0x28: stage9_kind_28(slot); break;
    case 0x29: stage9_kind_29(slot); break;
    case 0x2A: stage9_kind_2a(slot); break;   /* and kind $AA, which the table's index wraps to it */
    case 0x2B: stage9_kind_2b(slot); break;
    case 0x2C: stage9_kind_2c(slot); break;
    case 0x2D: stage9_kind_2d(slot); break;
    case 0x2E: stage9_kind_2e(slot); break;
    case 0x2F: stage9_kind_2f(slot); break;
    case 0x30: stage9_kind_30(slot); break;   /* and kind $B0, the flyer's hanger */
    case 0x31: stage9_kind_31(slot); break;
    case 0x32: stage9_kind_32(slot); break;
    case 0x33: stage9_kind_33(slot); break;
    case 0x34: stage9_kind_34(slot); break;
    case 0x35: stage9_kind_35(slot); break;
    case 0x36: stage9_kind_36(slot); break;
    case 0x37: stage9_kind_37(slot); break;
    case 0x38: stage9_kind_38(slot); break;
    case 0x39: stage9_kind_39(slot); break;
    case 0x44: stage9_kind_44(slot); break;
    case 0x3A: stage9_kind_3a(slot); break;
    case 0x3B: stage9_kind_3b(slot); break;
    case 0x3D: stage9_kind_3d(slot); break;
    case 0x3E: stage9_kind_3e(slot); break;
    case 0x3F: stage9_kind_3f(slot); break;
    case 0x40: stage9_kind_40(slot); break;
    case 0x41: stage9_kind_41(slot); break;
    case 0x42: stage9_kind_42(slot); break;
    case 0x45: stage9_kind_45(slot); break;
    case 0x46: stage9_kind_46(slot); break;
    case 0x49: stage9_kind_49(slot); break;
    case 0x48: stage9_kind_48(slot); break;
    case 0x4A: stage9_kind_4a(slot); break;
    case 0x4B: stage9_kind_4b(slot); break;
    case 0x4E: stage9_kind_4e(slot); break;
    case 0x4F: stage9_kind_4f(slot); break;
    case 0x50: stage9_kind_50(slot); break;
    default: unconverted(slot); break;
    }
}

const ObjectStage stage9_objects = { OVERLAY_SECTOR_0EB9, dispatch };
STATE_TARGET(stage9_objects);
