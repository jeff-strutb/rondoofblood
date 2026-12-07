/*
 * stage12.c: stage 12's object overlay (the record's sector 12D9 set): the dispatch by kind of its table at $ABAF (kinds $01 to $3C),
 * which names the same common objects as stages 9 and 10, the gate, and the stage's own kinds. A kind past the table's last entry
 * ($3C) stops the run with a message.
 *
 * The stage's own kinds (kind, the handler's address in the overlay, the record's routine where the record names it):
 *   $20  $D087  StartFrameByArgSet6_12DF
 *   $21  $D026  RunTimerThenStep12DF
 *   $22  $AE6E  SpewAndSettle12DA
 *   $23  $B120  JumpByStateTable12DB120
 *   $24  $AF1E  JumpByStateTable12DA71E
 *   $25  $B2AC  JumpByStateTable12DB2AC
 *   $26  $B39F  LoadSplash12DB
 *   $27  $AF93  JumpByStateTable12DA793
 *   $28  $B418  CheckedJump12DB418
 *   $29  $B83E  HomingBit12DC
 *   $2A  $B8C8  CheckedJump12DC0C8
 *   $2B  $B0A4  LoadPieceByWork12DB
 *   $2C  $BA1F  LeadTrail12DC
 *   $2D  $C037  StateWhileOwner12DD
 *   $2E  $C20F  ScatterFromSlot16_12DD
 *   $2F  $C199  JumpByStateTable12DD199
 *   $30  $C284  StartAngleByFacingArg12DD
 *   $31  $C358  CheckedJump12DD358
 *   $32  $C69D  BoxByLeader12DD
 *   $33  $C6F9  FlyOverWater12DD
 *   $34  $C74C  CarryThenByState12DD
 *   $35  $C878  AnimateByWorkDThenState12DE
 *   $36  $C9E5  PopThenRise12DE
 *   $37  $CA4C  CheckedJump12DE24C
 *   $38  $D025  an RTS
 *   $39  $CF43  FallingBit12DE
 *   $3A  $CEB6  LoadAimFromAbove12DE
 *   $3B  $CF83  ShieldOnSlot10_12DE
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/stage12.h"
#include "object/stage12_more.h"
#include "object/stage12s.h"
#include "object/stage2.h"
#include "object/stage2s.h"
#include "system/dev_state.h"

#define LAST_ENTRY 0x3Cu   /* the table at $ABAF holds 60 words, kinds $01 to $3C (disc 12DA:3AF); the next words are $0060 and $0100, not code */

/*
 * @routine 12D9:313 DispatchByKind12D9 (kind 0 does nothing)
 * @routine 12DA:773 RunThenFall12DA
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
    /* the common objects, as stages 9 and 10 */
    case 0x01: item_step_release_on_hit(slot); break;
    case 0x02: object_clear(slot); break;
    case 0x03: item_hurt_check_then_jump_by_state(slot, stage1_item_effect); break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x17: stage2_kind_17(slot); break;   /* @routine 12DA:01D TilePieceObject12DA */
    case 0x19: object_kind_19(slot); break;   /* the gate (the stage overlay's code at $9CCD, the secret routes' copy of it) */
    case 0x1A: item_start_thrown(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x1F: item_score_marker(slot); break;
    /* the overlay's empty handlers (the table names $AC27, an RTS; kind $38 names $D025, another) */
    case 0x14: case 0x15: case 0x16: case 0x18: case 0x38: case 0x3C:
        break;
    case 0x20: stage2s_kind_20(slot); break;
    case 0x21: stage12s_kind_21(slot); break;
    case 0x22: stage12_kind_22(slot); break;
    case 0x23: stage12_kind_23(slot); break;
    case 0x24: stage12s_kind_24(slot); break;   /* @routine 12DA:71E JumpByStateTable12DA71E */
    case 0x25: stage12_kind_25(slot); break;
    case 0x27: stage12_kind_27(slot); break;
    case 0x28: stage12_kind_28(slot); break;
    case 0x2A: stage12_kind_2a(slot); break;
    case 0x2C: stage12_kind_2c(slot); break;
    case 0x2D: stage12_kind_2d(slot); break;
    case 0x2F: stage12_kind_2f(slot); break;
    case 0x31: stage12_kind_31(slot); break;
    case 0x34: stage12_kind_34(slot); break;
    case 0x35: stage12_kind_35(slot); break;
    case 0x37: stage12_kind_37(slot); break;
    case 0x26: stage12_kind_26(slot); break;
    case 0x29: stage12_kind_29(slot); break;
    case 0x2B: stage12_kind_2b(slot); break;
    case 0x2E: stage12_kind_2e(slot); break;
    case 0x30: stage12_kind_30(slot); break;
    case 0x32: stage12_kind_32(slot); break;
    case 0x33: stage12_kind_33(slot); break;
    case 0x36: stage12_kind_36(slot); break;
    case 0x39: stage12_kind_39(slot); break;
    case 0x3A: stage12_kind_3a(slot); break;
    case 0x3B: stage12_kind_3b(slot); break;
    default:
        /* entry 0x3D and up: the table (kinds $01 to $3C) ends at kind $3C, and the words after it are not code */
        fprintf(stderr, "rondo: stage 12 dispatch: kind $%02X (table entry $%02X) is past the table's last entry $%02X\n", kind, entry, LAST_ENTRY);
        exit(1);
    }
}

const ObjectStage stage12_objects = { OBJECT_TABLES_STAGE12, dispatch };
STATE_TARGET(stage12_objects);
