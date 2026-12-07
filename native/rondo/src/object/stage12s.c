/*
 * stage12s.c: zStage 12's secret route's object overlay (the record's sector 13F9 set): the dispatch by kind of its table at
 * $ABAF, which names the same common objects as the other stages' (the candle, the things an enemy drops, the debris, the
 * thrown item, the score marker, the gate and the tile piece) and the stage's own kinds. A kind past the table's last entry ($44)
 * stops the run with a message.
 *
 * The stage's own kinds (kind, the handler's address in the overlay, the record's routine where the record names it):
 *   $20  $C444  StartFrameByArgSet6_13FD
 *   $21  $C458  TimedCry13FD
 *   $22  $AE36  SpewAndSettle13FA
 *   $24  $B13D  JumpByStateTable13FB13D
 *   $3C  $B2CA  ChannelByFrameBoss13FB
 *   $3D  $B92A  FollowSlot16UntilLow13FC
 *   $3E  $B94D  LoadScatter13FC
 *   $3F  $B9C2  CheckedJump13FC1C2
 *   $40  $C11C  CheckedJump13FD11C
 *   $41  $C289  AfterImage13FD
 *   $42  $C2B6  JumpByStateTable13FD2B6
 *   $43  $AEE6  SubStepPickup13FA6E6
 *   $44  $B084  FlungObject13FB
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/secret_pickup.h"
#include "object/stage2.h"
#include "object/stage2s.h"
#include "object/stage12s.h"
#include "system/dev_state.h"

#define LAST_ENTRY 0x44u   /* the table at $ABAF holds 68 words, kinds $01 to $44; the next words are $0060 and $0100, not code */

/*
 * @routine 13F9:313 DispatchByKind13F9 (kind 0 does nothing)
 * @routine 13FA:01D TilePieceObject13FA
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
    case 0x14: case 0x15: case 0x16: case 0x18: case 0x23: case 0x25: case 0x26: case 0x27:
    case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E: case 0x2F:
    case 0x30: case 0x31: case 0x32: case 0x33: case 0x34: case 0x35: case 0x36: case 0x37:
    case 0x38: case 0x39: case 0x3A: case 0x3B:
        break;
    case 0x20: stage2s_kind_20(slot); break;   /* @routine 13FD:444 StartFrameByArgSet6_13FD */
    case 0x21: stage12s_kind_21(slot); break;
    case 0x22: stage12s_kind_22(slot); break;
    case 0x24: stage12s_kind_24(slot); break;
    case 0x3C: stage12s_kind_3c(slot); break;
    case 0x3D: stage12s_kind_3d(slot); break;
    case 0x3E: stage12s_kind_3e(slot); break;
    case 0x3F: stage12s_kind_3f(slot); break;
    case 0x40: stage12s_kind_40(slot); break;
    case 0x41: stage12s_kind_41(slot); break;
    case 0x42: stage12s_kind_42(slot); break;
    case 0x43: secret_pickup(slot, OBJECT_TABLES_STAGE12S); break;
    case 0x44: secret_piece(slot, OBJECT_TABLES_STAGE12S); break;
    default:
        /* entry $45 and up: the table (kinds $01 to $44) ends at kind $44, and the words after it are not code */
        fprintf(stderr, "rondo: stage 12 secret dispatch: kind $%02X (table entry $%02X) is past the table's last entry $%02X\n", kind, entry, LAST_ENTRY);
        exit(1);
    }
}

const ObjectStage stage12s_objects = { OBJECT_TABLES_STAGE12S, dispatch };
STATE_TARGET(stage12s_objects);
