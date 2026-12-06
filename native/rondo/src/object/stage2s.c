/*
 * stage2s.c: zStage 2's secret route's object overlay (the record's sector 05C9 set): the dispatch by kind of its table at
 * $AB3A, which names the same common objects as the other stages' (the candle, the things an enemy drops, the debris, the
 * thrown item, the score marker, the gate and the tile piece) and the stage's own kinds. A kind not converted yet prints its
 * number once on stderr and does nothing.
 *
 * The stage's own kinds (kind, the handler's address in the overlay, the record's routine where the record names it):
 *   $20  $BCD8  LoadFrameByArg05CC
 *   $21  $BC98  LoadRecordThenClearEnemiesAtScreen2
 *   $22  $AE90  SubStepPickup05CA690
 *   $23  $B02A  FlungObject05CB
 *   $24  $B13F  BossFrameRoutinesC
 *   $25  $B8E9  JumpByStateTable05CC0E9
 *   $26  $BA82  LoadRecordThenFollowOrHomeIn
 *   $27  $B0E3  LoadRecordThenRecordEventAtFifth
 *   $28  $BB76  CountFramesThenRunByState
 *   $29  $BC30  LoadRecordRandomFlingOrFall
 */
#include <stdio.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/secret_pickup.h"
#include "object/stage2.h"
#include "object/stage2s.h"
#include "system/dev_state.h"

#define KINDS 256u

static void unconverted(unsigned slot)
{
    static uint8_t said[KINDS];
    uint8_t kind = g.objects[slot].kind;

    if (!said[kind]) {
        said[kind] = 1;
        fprintf(stderr, "rondo: object kind $%02X is not converted yet (zStage 2 secret's dispatch): a stand-in does nothing\n", kind);
    }
}

/*
 * @routine 05C9:313 DispatchByKind05C9 (the table is at $AB3A; kind 0 does nothing)
 * @routine 05CA:01D TilePieceObject05CA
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
    /* the overlay's empty handlers */
    case 0x14: case 0x15: case 0x16: case 0x18: case 0x2A:
        break;
    case 0x22: secret_pickup(slot, OVERLAY_SECTOR_05C9); break;
    case 0x23: secret_piece(slot, OVERLAY_SECTOR_05C9); break;
    case 0x20: stage2s_kind_20(slot); break;
    case 0x21: stage2s_kind_21(slot); break;
    case 0x24: stage2s_kind_24(slot); break;
    case 0x25: stage2s_kind_25(slot); break;
    case 0x26: stage2s_kind_26(slot); break;
    case 0x27: stage2s_kind_27(slot); break;
    case 0x28: stage2s_kind_28(slot); break;
    case 0x29: stage2s_kind_29(slot); break;
    default: unconverted(slot); break;
    }
}

const ObjectStage stage2s_objects = { OVERLAY_SECTOR_05C9, dispatch };
STATE_TARGET(stage2s_objects);
