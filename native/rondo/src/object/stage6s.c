/*
 * stage6s.c: zStage 6's secret route's object overlay (the record's sector 0B49 set): the dispatch by kind of its table at
 * $AA35, which names the same common objects as the other stages' (the candle, the things an enemy drops, the debris, the
 * thrown item, the score marker, the gate and the tile piece) and the stage's own kinds. The table has $31 entries; a kind whose
 * entry lies past them stops the game with a message (the original would jump into the bytes that follow the table).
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
#include <stdlib.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/secret_pickup.h"
#include "object/stage2.h"
#include "object/stage2s.h"
#include "object/stage6s.h"
#include "system/dev_state.h"

#define LAST_ENTRY 0x31u

/* A kind whose table entry lies past the table's last: the original jumps into the bytes that follow the table. */
static void past_the_table(unsigned slot)
{
    fprintf(stderr, "rondo: Stage 6 secret's dispatch table has no entry for object kind $%02X\n", (unsigned)g.objects[slot].kind);
    exit(1);
}

/* A state or substate past its jump table's last entry: the original jumps into the bytes that follow the table. */
void stage6s_past_the_table(const char *routine, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: value %u is past the jump table's %u entries\n", routine, value, limit);
    exit(1);
}

/*
 * @routine 0B49:313 DispatchByKind0B49 (the table is at $AA35; kind 0 does nothing)
 * @routine 0B4A:01D TilePieceObject0B4A
 * WHAT IT DOES: Sends an object to the code its kind names (the overlay's table holds one address per kind, kind 1 first).
 * WAITS: no.
 */
static void dispatch(unsigned slot)
{
    /* the table is indexed by the kind less one, doubled in a byte: a kind from $81 on goes round to the table's start again */
    unsigned kind = g.objects[slot].kind;
    unsigned entry = kind == 0 ? 0 : ((kind - 1u) & 0x7Fu) + 1u;

    if (entry > LAST_ENTRY) {
        past_the_table(slot);
        return;
    }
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
    case 0x21: secret_pickup(slot, OBJECT_TABLES_STAGE6S); break;
    case 0x22: secret_piece(slot, OBJECT_TABLES_STAGE6S); break;
    case 0x20: stage2s_kind_20(slot); break;   /* @routine 0B4A:38B StartFrameByArgSet6_0B4A: stage 2 secret's $20, byte for byte */
    case 0x23: stage6s_kind_23(slot); break;
    case 0x24: stage6s_kind_24(slot); break;
    case 0x25: stage6s_kind_25(slot); break;
    case 0x26: stage6s_kind_26(slot); break;
    case 0x27: stage6s_kind_27(slot); break;
    case 0x28: stage6s_kind_28(slot); break;
    case 0x29: stage6s_kind_29(slot); break;
    case 0x2A: stage6s_kind_2a(slot); break;
    case 0x2B: stage6s_kind_2b(slot); break;
    case 0x2C: stage6s_kind_2c(slot); break;
    case 0x2D: stage6s_kind_2d(slot); break;
    case 0x2E: stage6s_kind_2e(slot); break;
    case 0x2F: if (g.objects[slot].state == 0) (void)object_load_record(slot); break;   /* @routine 0B4B:01E LoadRecordInStateZero */
    case 0x30: stage6s_kind_30(slot); break;
    case 0x31: stage6s_kind_31(slot); break;
    }
}

const ObjectStage stage6s_objects = { OBJECT_TABLES_STAGE6S, dispatch };
STATE_TARGET(stage6s_objects);
