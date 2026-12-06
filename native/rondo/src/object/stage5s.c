/*
 * stage5s.c: zStage 5's secret route's object overlay (the record's sector 09E9 set): the dispatch by kind of its table at
 * $AB3A, which names the same common objects as the other stages' (the candle, the things an enemy drops, the debris, the
 * thrown item, the score marker, the gate and the tile piece) and the stage's own kinds. A kind not converted yet prints its
 * number once on stderr and does nothing.
 *
 * The stage's own kinds (kind, the handler's address in the overlay, the record's routine where the record names it):
 *   $20  $BFA8  StartFrameByArgSet6_09EC
 *   $21  $AD47  StepWithHitTable
 *   $22  $B6CD  StartOnPlayerAnimation
 *   $23  $B4FF  PickWaterOnTenth
 *   $24  $B725  StartFallingSpark09
 *   $25  $C0EA  StartThenStepList
 *   $26  $BFBC  JumpByStateTable
 *   $27  $B7A4  FollowPlayerHitbox
 *   $28  $B7D3  JumpByStateTable09EB7D3
 *   $29  $B83C  CheckThenJump09EC03C
 *   $2A  $B98D  JumpByStateTable09EC18D
 *   $2B  $BA23  JumpByStateTable09EC223
 *   $2C  $BA7C  LoadTwoSpeeds09EC
 *   $2D  $BF68  RainKind9D_09EC
 *   $2E  $BB1A  LoadThenRideSlot10_09EC
 *   $2F  $BB40  ScatterBit09EC
 *   $30  $BBD9  LoadFaceOrListClear09EC
 *   $31  $BD11  SubStepPickup09EC511
 *   $32  $BEAF  FlungObject09EC
 */
#include <stdio.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/secret_pickup.h"
#include "object/stage2.h"
#include "object/stage2s.h"
#include "object/stage5s.h"
#include "system/dev_state.h"

#define KINDS 256u

static void unconverted(unsigned slot)
{
    static uint8_t said[KINDS];
    uint8_t kind = g.objects[slot].kind;

    if (!said[kind]) {
        said[kind] = 1;
        fprintf(stderr, "rondo: object kind $%02X is not converted yet (zStage 5 secret's dispatch): a stand-in does nothing\n", kind);
    }
}

/*
 * @routine 09E9:313 DispatchByKind09E9 (the table is at $AB3A; kind 0 does nothing)
 * @routine 09EA:01D TilePieceObject09EA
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
    case 0x14: case 0x15: case 0x16: case 0x18:
        break;
    case 0x31: secret_pickup(slot, OVERLAY_SECTOR_09E9); break;
    case 0x32: secret_piece(slot, OVERLAY_SECTOR_09E9); break;
    case 0x20: stage2s_kind_20(slot); break;   /* @routine 09EC:7A8 StartFrameByArgSet6_09EC: stage 2 secret's $20, byte for byte */
    case 0x21: stage5s_kind_21(slot); break;
    case 0x22: stage5s_kind_22(slot); break;
    case 0x23: stage5s_kind_23(slot); break;
    case 0x24: stage5s_kind_24(slot); break;
    case 0x25: stage5s_kind_25(slot); break;
    case 0x26: stage5s_kind_26(slot); break;
    case 0x27: stage5s_kind_27(slot); break;
    case 0x28: stage5s_kind_28(slot); break;
    case 0x29: stage5s_kind_29(slot); break;
    case 0x2A: stage5s_kind_2a(slot); break;
    case 0x2B: stage5s_kind_2b(slot); break;
    case 0x2C: stage5s_kind_2c(slot); break;
    case 0x2D: stage5s_kind_2d(slot); break;
    case 0x2E: stage5s_kind_2e(slot); break;
    case 0x2F: stage5s_kind_2f(slot); break;
    case 0x30: stage5s_kind_30(slot); break;
    default: unconverted(slot); break;
    }
}

const ObjectStage stage5s_objects = { OVERLAY_SECTOR_09E9, dispatch };
STATE_TARGET(stage5s_objects);
