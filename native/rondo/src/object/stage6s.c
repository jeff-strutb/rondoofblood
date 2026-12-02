/*
 * stage6s.c: zStage 6's secret route's object overlay (the record's sector 0B49 set): the dispatch by kind of its table at
 * $AA35, which names the same common objects as the other stages' (the candle, the things an enemy drops, the debris, the
 * thrown item, the score marker, the gate and the tile piece) and the stage's own kinds. A kind not converted yet prints its
 * number once on stderr and does nothing.
 *
 * The stage's own kinds (kind, the handler's address in the overlay, the record's routine where the record names it):
 *   $20  $AB8B  StartFrameByArgSet6_0B4A
 *   $21  $B11B  SubStepPickup0B4B11B
 *   $22  $B2B5  FlungObject0B4B
 *   $23  $AEB6  BossPhasesHurtFallAndTileWrites
 *   $24  $B556  BossFrameRoutinesB
 *   $25  $BF0C  FlyFromSlot10_0B4C
 *   $26  $BFB1  FollowObject10HitBoxByFrame
 *   $27  $BF55  LoadRecordLeapByNumberThenFall
 *   $28  $ACA8  LoadRecordFlingThenFall
 *   $29  $ACDC  JumpByStateTable0B4A4DC
 *   $2A  $AD73  JumpByStateTable0B4A573
 *   $2B  $AF9D  LoadRecordThenWatchThenDropTwice
 *   $2C  $C08F  JumpByStateTable0B4D08F
 *   $2D  $BFFF  LoadFrame4OrFall0B4C
 *   $2E  $C013  JumpByStateTable0B4D013
 *   $2F  $B01E  LoadRecordInStateZero
 *   $30  $C0FF  JumpByStateTable0B4D0FF
 *   $31  $AE79  BlinkThenWakeOther0B4A
 */
#include <stdio.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage6s.h"

#define KINDS 256u

static void unconverted(unsigned slot)
{
    static uint8_t said[KINDS];
    uint8_t kind = g.objects[slot].kind;

    if (!said[kind]) {
        said[kind] = 1;
        fprintf(stderr, "rondo: object kind $%02X is not converted yet (zStage 6 secret's dispatch): a stand-in does nothing\n", kind);
    }
}

/*
 * @routine 0B49:313 DispatchByKind0B49 (the table is at $AA35; kind 0 does nothing)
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
    default: unconverted(slot); break;
    }
}

const ObjectStage stage6s_objects = { OVERLAY_SECTOR_0B49, dispatch };
