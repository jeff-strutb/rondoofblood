/*
 * stage8.c: stage 8's object overlay (the record's sector 0D59 set): the dispatch by kind of its table at $AB77, which names the
 * same common objects as the other stages (the candle, the things an enemy drops, the debris, the thrown item, the score marker),
 * the gate, the stage objects that wait for a hit, and the stage's own kinds. A kind not converted yet prints its number once on
 * stderr and does nothing. The stage's own kinds are added in the files stage8_*.c, one case each.
 */
#include <stdio.h>

#include "object/object.h"
#include "object/gate.h"
#include "object/lob.h"
#include "object/stage2.h"
#include "object/stage8.h"
#include "object/tile_piece.h"
#include "system/dev_state.h"

#define KINDS 256u

static void unconverted(unsigned slot)
{
    static uint8_t said[KINDS];
    uint8_t kind = g.objects[slot].kind;

    if (!said[kind]) {
        said[kind] = 1;
        fprintf(stderr, "rondo: object kind $%02X is not converted yet (stage 8's dispatch): a stand-in does nothing\n", kind);
    }
}

/*
 * @routine 0D59:313 DispatchByKind0D59 (the table is at $AB77; kind 0 does nothing)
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
    case 0x3B: stage2_kind_27(slot); break;
    case 0x39: stage2_kind_28(slot); break;
    /* the stage's gate */
    case 0x19: object_kind_19(slot); break;
    /* the overlay's empty handler (the table names $AC5F) */
    case 0x14: case 0x15: case 0x16: case 0x18: case 0x4D: case 0x4E:
        break;
    /* the table names a bare return ($B0CA, $BD1A, $BFBA, $BD1B, $BD19) */
    case 0x28: case 0x29: case 0x2A: case 0x34: case 0x4B: case 0x4C:
        break;
    /* the stage's own kinds */
    case 0x20: case 0x4A: stage8_kind_20(slot); break;
    case 0x2B: case 0x2C: case 0x3A: stage8_kind_2b(slot); break;
    case 0x2D: stage8_kind_2d(slot); break;
    case 0x2E: stage8_kind_2e(slot); break;
    case 0x2F: stage8_kind_2f(slot); break;
    case 0x30: stage8_kind_30(slot); break;
    case 0x31: stage8_kind_31(slot); break;
    case 0x32: stage8_kind_32(slot); break;
    case 0x33: stage8_kind_33(slot); break;
    case 0x35: stage8_kind_35(slot); break;
    case 0x36: stage8_kind_36(slot); break;
    case 0x37: stage8_kind_37(slot); break;
    case 0x38: stage8_kind_38(slot); break;
    case 0x3C: stage8_kind_3c(slot); break;
    case 0x3D: stage8_kind_3d(slot); break;
    case 0x3E: stage8_kind_3e(slot); break;
    case 0x48: stage8_kind_48(slot); break;
    /* @routine 0D5E:3B2 (at $CBB2) the lob, @routine 0D5E:41C (at $CC1C) the faller: stage 7's code with this overlay's tables */
    case 0x40: stage8_kind_40(slot); break;
    case 0x59: case 0x5A: case 0x5B: case 0x5C: stage8_kind_59_to_5c(slot); break;
    /* @routine 0D5A:01D TilePieceObject0D5A: stage 7's tile piece, byte for byte but its two table places (data/object_tables.c) */
    case 0x17: tile_piece_with_debris(slot); break;
    case 0x43: stage8_kind_43(slot); break;
    case 0x44: stage8_kind_44(slot); break;
    case 0x5F: stage8_kind_5f(slot); break;
    case 0x3F: stage8_kind_3f(slot); break;
    case 0x47: stage8_kind_47(slot); break;
    case 0x49: stage8_kind_49(slot); break;
    case 0x5D: stage8_kind_5d(slot); break;
    case 0x45: stage8_kind_45(slot); break;
    case 0x46: stage8_kind_46(slot); break;
    case 0x4F: stage8_kind_4f(slot); break;
    case 0x50: stage8_kind_50(slot); break;
    case 0x51: stage8_kind_51(slot); break;
    case 0x52: stage8_kind_52(slot); break;
    case 0x53: stage8_kind_53(slot); break;
    case 0x54: stage8_kind_54(slot); break;
    case 0x55: stage8_kind_55(slot); break;
    case 0x5E: stage8_kind_5e(slot); break;
    case 0x56: stage8_kind_56(slot); break;
    case 0x57: stage8_kind_57(slot); break;
    case 0x58: stage8_kind_58(slot); break;
    case 0x41: object_lob(slot, OVERLAY_SECTOR_0D59); break;
    case 0x42: object_faller(slot, OVERLAY_SECTOR_0D59); break;
    case 0x21: stage8_kind_21(slot); break;
    case 0x22: stage8_kind_22(slot); break;
    case 0x23: stage8_kind_23(slot); break;
    case 0x24: stage8_kind_24(slot); break;
    case 0x25: stage8_kind_25(slot); break;
    case 0x26: stage8_kind_26(slot); break;
    case 0x27: stage8_kind_27(slot); break;
    default: unconverted(slot); break;
    }
}

const ObjectStage stage8_objects = { OVERLAY_SECTOR_0D59, dispatch };
STATE_TARGET(stage8_objects);
