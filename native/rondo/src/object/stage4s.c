/*
 * stage4s.c: Stage 4's secret route's object overlay (the record's sector 0889 set): the dispatch by kind of its table at
 * $AA35, which names the same common objects as the other stages' (the candle, the things an enemy drops, the debris, the
 * thrown item, the score marker, the gate and the tile piece) and the stage's own kinds.
 *
 * The stage's own kinds (kind, the handler's address in the overlay, the record's routine where the record names it):
 *   $20  $AD6A  RunAndRecordPath088A
 *   $21  $BBFB  RiderOfSlot0_088C
 *   $22  $BC3C  StartThenWaitForField83
 *   $23  $B665  MoveOrAimShot088B
 *   $24  $AB04  JumpByStateTable088A304
 *   $25  $AB59  StartThenFallAlongList
 *   $26  $B68F  LoadThenByWorkOverOrigin088B
 *   $27  $AB7F  JumpByStateTable088A37F
 *   $28  $ACE4  JumpByStateTable088A4E4
 *   $29  $B7AF  FollowSlot10WithHitBox
 *   $2A  $BD92  StartFrameByArgSet6_088C
 *   $2B  $B7FF  JumpByStateTable088B7FF
 *   $2C  $B870  LoadSpeedThenFall088C
 *   $2D  $BFCB  SubStepPickup088C7CB
 *   $2E  $C166  FlungObject088D
 *   $2F  $BBE6  LoadScriptInStageFiveClear088C
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/secret_pickup.h"
#include "object/stage2.h"
#include "object/stage2s.h"
#include "object/stage4s.h"
#include "system/dev_state.h"

/*
 * @routine 0889:313 DispatchByKind0889 (the table is at $AA35; kind 0 does nothing)
 * @routine 088A:01D TilePieceObject088A
 * WHAT IT DOES: Sends an object to the code its kind names (the overlay's table holds one address per kind, kind 1 first).
 * WAITS: no.
 */
static void dispatch(unsigned slot)
{
    /* the table is indexed by the kind less one, doubled in a byte: a kind from $81 on goes round to the table's start again (the
       stage's object stream starts kinds $81, $97, $99, $A1, $A2, $A4, $A7 and $AF, the kinds $01, $17, $19, $21, $22, $24, $27 and $2F here) */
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
    case 0x14: case 0x15: case 0x16: case 0x18:
        break;
    case 0x2D: secret_pickup(slot, OBJECT_TABLES_STAGE4S); break;
    case 0x2E: secret_piece(slot, OBJECT_TABLES_STAGE4S); break;
    case 0x20: stage4s_kind_20(slot); break;
    case 0x21: stage4s_kind_21(slot); break;
    case 0x22: stage4s_kind_22(slot); break;
    case 0x23: stage4s_kind_23(slot); break;
    case 0x24: stage4s_kind_24(slot); break;
    case 0x25: stage4s_kind_25(slot); break;
    case 0x26: stage4s_kind_26(slot); break;
    case 0x27: stage4s_kind_27(slot); break;
    case 0x28: stage4s_kind_28(slot); break;
    case 0x29: stage4s_kind_29(slot); break;
    case 0x2A: stage2s_kind_20(slot); break;   /* @routine 088C:592 StartFrameByArgSet6_088C: the reference's frame_by_arg_at body, as stage 2 secret's $20 */
    case 0x2B: stage4s_kind_2b(slot); break;
    case 0x2C: stage4s_kind_2c(slot); break;
    case 0x2F: stage4s_kind_2f(slot); break;
    /* The original's table has 47 entries (kinds 1 to $2F); a kind whose wrapped entry is 0x30 to 0x80 indexes code bytes past the
     * table there, so the original has no handler for it. The stage's stream starts no such kind. */
    default:
        fprintf(stderr, "rondo: DispatchByKind0889: object kind 0x%02X (table entry 0x%02X) is past the table's last entry 0x2F\n",
                kind, entry);
        exit(1);
    }
}

const ObjectStage stage4s_objects = { OBJECT_TABLES_STAGE4S, dispatch };
STATE_TARGET(stage4s_objects);
