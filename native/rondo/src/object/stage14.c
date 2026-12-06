/*
 * stage14.c: zStage 14's main route's object overlay (the record's sector 1619 set): the dispatch by kind of its table at $AB77 (kinds $01 to
 * $55), which names the same common objects as stage 10's (the same bytes but for the per-overlay table operands, which the overlay's places
 * give), the gate, the stage objects that wait for a hit, and the stage's own kinds (stage14_*.c).
 *
 * The stage's own kinds (kind, the handler's address in the overlay, the record's routine where the record names it):
 *   $20 $D6B4 StartFrameByArg161F (stage 10's kind $20, byte for byte)   $21 $CA57 JumpByStateTable161E257
 *   $22 $CDE5 LoadThenListClear161E     $24 $D06A ConveyorLift161F        $27 $D1D4 LoadItemByArg161F
 *   $28 $D1BD RecordWhenRouted161F      $29 $D203 ScriptByScroll161F      $2A $D3E3 JumpByStateTable161F3E3
 *   $2B $B126 SpawnerWithScrollGates    $2C $B1C6 JumpByStateTable161B1C6 $2D $B2E2 CheckedJump161B2E2
 *   $2E $B31F CheckedJump161B31F        $2F $B555 ScatterByFacing161B     $31 $B5A7 DripSpawner161B
 *   $32 $B605 CheckedJump161B605        $34 $B741 LoadRandomPiece161B     $35 $B7A3 CheckThenJump161B7A3
 *   $36 $BA19 LoadLeapByDistance161C    $37 $BA83 TossThenBecome9B161C    $3F $CF99 HitCountdownThenTileRows161E
 *   $40 $CF73 LoadDriftOrFall161E       $41 $D21E CrushingPlatform161F    $42 $CF00 ConveyorByCharacter161E
 *   $43 $D5C0 JumpByStateTable161F5C0   $44 $D269 RiseWithRoute161F       $45 $CE50 BobbingLift161E
 *   $46 $D292 StartOnly161F             $47 $BAC4 CheckedJump161C2C4      $48 $BF32 BoxByPreviousFrame161C
 *   $49 $BDF2 LoadHopScatter161C        $4A $BF7D ChecksThenByState161C   $4B $C43A LoadAimThenList161D
 *   $4C $C47B LoadBySlot161D            $4D $C5A4 CheckedJump161D5A4      $4E $C87F BoxByPreviousFrame161E
 *   $4F $C925 StartDelayedFallByArg161E $50 $C9AC (an RTS)                $51 $BE6E LoadShard161C
 *   $52 $D29B CopySlotsFlipped161F      $53 $CE17 LoadRecordThenDriftAndCount $54 $D675 ExitByDoor161F
 *   $55 $C9AD SwoopingBird161E
 */
#include <stdio.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/stage10.h"
#include "object/stage14.h"
#include "object/stage2.h"
#include "system/dev_state.h"

#define KINDS 256u

static void unconverted(unsigned slot)
{
    static uint8_t said[KINDS];
    uint8_t kind = g.objects[slot].kind;

    if (!said[kind]) {
        said[kind] = 1;
        fprintf(stderr, "rondo: object kind $%02X is not converted yet (zStage 14's dispatch): a stand-in does nothing\n", kind);
    }
}

/*
 * @routine 1619:313 DispatchByKind1619 (the table is at $AB77; kind 0 does nothing; the same bytes as 0EB9:313)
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
    /* the common objects, as stage 10's */
    case 0x01: item_step_release_on_hit(slot); break;
    case 0x02: object_clear(slot); break;
    case 0x03: item_hurt_check_then_jump_by_state(slot, stage1_item_effect); break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x17: stage2_kind_17(slot); break;   /* @routine 161A:01D TilePieceObject161A: stage 2's, byte for byte but for its tables */
    case 0x19: object_kind_19(slot); break;   /* the stage's gate (the stage overlay's code at $99BB) */
    case 0x1A: item_start_thrown(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x1F: item_score_marker(slot); break;
    /* the stage objects that wait for a hit: the stage overlay's code at $8AA4 and $8AFC, stage 2's bytes */
    case 0x23: case 0x26: stage2_kind_28(slot); break;
    case 0x25: stage2_kind_27(slot); break;
    /* the overlay's empty handler (the table names $AC21 and $C9AC, each an RTS) */
    case 0x14: case 0x15: case 0x16: case 0x18: case 0x30: case 0x33:
    case 0x38: case 0x39: case 0x3A: case 0x3B: case 0x3C: case 0x3D: case 0x3E: case 0x50:
        break;
    case 0x20: stage10_kind_20(slot); break;  /* @routine 161F:6B4 StartFrameByArg161F: stage 10's $20, byte for byte */
    case 0x21: stage14_kind_21(slot); break;  /* and kind $A1, which the table's index wraps to it */
    case 0x22: stage14_kind_22(slot); break;
    case 0x24: stage14_kind_24(slot); break;
    case 0x27: stage14_kind_27(slot); break;
    case 0x28: stage14_kind_28(slot); break;
    case 0x29: stage14_kind_29(slot); break;
    case 0x2A: stage14_kind_2a(slot); break;  /* and kind $AA */
    case 0x2B: stage14_kind_2b(slot); break;
    case 0x2C: stage14_kind_2c(slot); break;
    case 0x2D: stage14_kind_2d(slot); break;
    case 0x2E: stage14_kind_2e(slot); break;
    case 0x2F: stage14_kind_2f(slot); break;
    case 0x31: stage14_kind_31(slot); break;
    case 0x32: stage14_kind_32(slot); break;
    case 0x34: stage14_kind_34(slot); break;
    case 0x35: stage14_kind_35(slot); break;
    case 0x36: stage14_kind_36(slot); break;
    case 0x37: stage14_kind_37(slot); break;
    case 0x3F: stage14_kind_3f(slot); break;
    case 0x40: stage14_kind_40(slot); break;
    case 0x41: stage14_kind_41(slot); break;
    case 0x42: stage14_kind_42(slot); break;
    case 0x43: stage14_kind_43(slot); break;
    case 0x44: stage14_kind_44(slot); break;
    case 0x45: stage14_kind_45(slot); break;
    case 0x46: stage14_kind_46(slot); break;
    case 0x47: stage14_kind_47(slot); break;
    case 0x48: stage14_kind_48(slot); break;
    case 0x49: stage14_kind_49(slot); break;
    case 0x4A: stage14_kind_4a(slot); break;
    case 0x4B: stage14_kind_4b(slot); break;
    case 0x4C: stage14_kind_4c(slot); break;
    case 0x4D: stage14_kind_4d(slot); break;
    case 0x4E: stage14_kind_4e(slot); break;
    case 0x4F: stage14_kind_4f(slot); break;
    case 0x51: stage14_kind_51(slot); break;
    case 0x52: stage14_kind_52(slot); break;
    case 0x53: stage14_kind_53(slot); break;
    case 0x54: stage14_kind_54(slot); break;
    case 0x55: stage14_kind_55(slot); break;
    default: unconverted(slot); break;
    }
}

const ObjectStage stage14_objects = { OVERLAY_SECTOR_1619, dispatch };
STATE_TARGET(stage14_objects);
