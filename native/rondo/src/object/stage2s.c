/*
 * stage2s.c: zStage 2's secret route's object overlay: the dispatch by kind, which names the same common objects as the other
 * stages' (the candle, the things an enemy drops, the debris, the thrown item, the score marker, the gate and the tile piece)
 * and the stage's own kinds.
 *
 * The stage's own kinds (kind, the record's routine where the record names it):
 *   $20  LoadFrameByArg05CC
 *   $21  LoadRecordThenClearEnemiesAtScreen2
 *   $22  SubStepPickup05CA690
 *   $23  FlungObject05CB
 *   $24  BossFrameRoutinesC
 *   $25  JumpByStateTable05CC0E9
 *   $26  LoadRecordThenFollowOrHomeIn
 *   $27  LoadRecordThenRecordEventAtFifth
 *   $28  CountFramesThenRunByState
 *   $29  LoadRecordRandomFlingOrFall
 */
#include <stdio.h>
#include <stdlib.h>
#include "object/gate.h"
#include "object/object.h"
#include "object/secret_pickup.h"
#include "object/stage2.h"
#include "object/stage2s.h"
#include "system/dev_state.h"

/*
 * @routine 05C9:313 DispatchByKind05C9 (kind 0 does nothing)
 * @routine 05CA:01D TilePieceObject05CA
 * WHAT IT DOES: Sends an object to the code its kind names (the overlay's table holds one address per kind, kind 1 first).
 * WAITS: no.
 */
static void dispatch(unsigned slot)
{
    /* the table is indexed by the kind less one, doubled in a byte (the reference's dispatch_by_kind in object_dispatch.c: `third = (uint8_t)(second << 1)`):
       a kind from $81 on goes round to the table's start again, and such kinds are in use: the boss's pieces are kind $9E
       (stage2s_boss.c), which reaches the debris at entry $1E. The cases below cover the entries $01 to $2A, the overlay's 42
       kinds (record_count of its records in gen/object_05C9_data.c). */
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
    case 0x22: secret_pickup(slot, OBJECT_TABLES_STAGE2S); break;
    case 0x23: secret_piece(slot, OBJECT_TABLES_STAGE2S); break;
    case 0x20: stage2s_kind_20(slot); break;
    case 0x21: stage2s_kind_21(slot); break;
    case 0x24: stage2s_kind_24(slot); break;
    case 0x25: stage2s_kind_25(slot); break;
    case 0x26: stage2s_kind_26(slot); break;
    case 0x27: stage2s_kind_27(slot); break;
    case 0x28: stage2s_kind_28(slot); break;
    case 0x29: stage2s_kind_29(slot); break;
    default:
        fprintf(stderr, "rondo: stage2s dispatch: kind $%02X (entry $%02X) is past the last of the overlay's 42 ($2A)\n", kind, entry);
        exit(1);
    }
}

const ObjectStage stage2s_objects = { OBJECT_TABLES_STAGE2S, dispatch };
STATE_TARGET(stage2s_objects);
