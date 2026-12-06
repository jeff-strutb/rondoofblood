/*
 * stage7s.c: zStage 7's secret route's object overlay (the record's sector 0CA9 set): the dispatch by kind of its table at
 * $AB9D, which names the same common objects as the other stages' (the candle, the things an enemy drops, the debris, the
 * thrown item, the score marker, the gate and the tile piece) and the stage's own kinds. A kind not converted yet prints its
 * number once on stderr and does nothing.
 *
 * The stage's own kinds (kind, the handler's address in the overlay, the record's routine where the record names it):
 *   $21  $C165  WatchVramForMark
 *   $22  $C0BC  ShatterOnHits
 *   $23  $B12F  JumpByStateTable0CAB12F
 *   $24  $B18E  StepWithGuardTable
 *   $25  $BA82  FollowAndFacePlayer
 *   $26  $BB4E  StartSideDrifter
 *   $27  $BC7A  JumpByStateTable0CAC47A
 *   $28  $BAEF  StartSoundedPiece
 *   $29  $BBC1  StartScatteringPiece
 *   $2A  $BD9D  JumpByStateTable0CAC59D
 *   $2B  $BEC3  JumpByStateTable0CAC6C3
 *   $2C  $BFBE  JumpByStateTable0CAC7BE
 *   $2D  $C066  SparkPop0CAD
 *   $2E  $AEDC  SubStepPickup0CAA6DC
 *   $2F  $B076  FlungObject0CAB
 */
#include <stdio.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/secret_pickup.h"
#include "object/stage2.h"
#include "object/stage7s.h"
#include "system/dev_state.h"

#define KINDS 256u

static void unconverted(unsigned slot)
{
    static uint8_t said[KINDS];
    uint8_t kind = g.objects[slot].kind;

    if (!said[kind]) {
        said[kind] = 1;
        fprintf(stderr, "rondo: object kind $%02X is not converted yet (zStage 7 secret's dispatch): a stand-in does nothing\n", kind);
    }
}

/*
 * @routine 0CA9:313 DispatchByKind0CA9 (the table is at $AB9D; kind 0 does nothing)
 * @routine 0CAA:01D TilePieceObject0CAA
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
    /* the objects every overlay has, with this overlay's tables */
    case 0x01:
        item_step_release_on_hit(slot);
        break;
    case 0x02:
        object_clear(slot);
        break;
    case 0x03:
        item_hurt_check_then_jump_by_state(slot, stage1_item_effect);
        break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x17:
        stage2_kind_17(slot);
        break;
    case 0x19:
        object_kind_19(slot);
        break;
    case 0x1A:
        item_start_thrown(slot);
        break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E:
        object_kind_debris(slot);
        break;
    case 0x1F:
        item_score_marker(slot);
        break;
    case 0x20:
        stage2_kind_27(slot);
        break;
    /* the overlay's empty handlers */
    case 0x14: case 0x15: case 0x16: case 0x18:
        break;
    case 0x2E: secret_pickup(slot, OVERLAY_SECTOR_0CA9); break;
    case 0x2F: secret_piece(slot, OVERLAY_SECTOR_0CA9); break;
    case 0x21: stage7s_kind_21(slot); break;
    case 0x22: stage7s_kind_22(slot); break;
    case 0x23: stage7s_kind_23(slot); break;
    case 0x24: stage7s_kind_24(slot); break;
    case 0x25: stage7s_kind_25(slot); break;
    case 0x26: stage7s_kind_26(slot); break;
    case 0x27: stage7s_kind_27(slot); break;
    case 0x28: stage7s_kind_28(slot); break;
    case 0x29: stage7s_kind_29(slot); break;
    case 0x2A: stage7s_kind_2a(slot); break;
    case 0x2B: stage7s_kind_2b(slot); break;
    case 0x2C: stage7s_kind_2c(slot); break;
    case 0x2D: stage7s_kind_2d(slot); break;
    default: unconverted(slot); break;
    }
}

const ObjectStage stage7s_objects = { OVERLAY_SECTOR_0CA9, dispatch };
STATE_TARGET(stage7s_objects);
