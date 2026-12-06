/*
 * stage16.c: stage 16's object overlay (the record's sector 18D9 set): the dispatch by kind of its table at $AAD5 (kinds $01 to $32),
 * which names the same common objects as stage 10's (the same bytes but for the per-overlay table operands, which the overlay's places
 * give), the gate (the secret routes' copy of its code, at $9CCD), the stage objects that wait for a hit, the secret routes'
 * pickup and the piece it sends, and the stage's own kinds. A kind not converted yet prints its number once on stderr and does nothing.
 *
 * The stage's own kinds (kind, the handler's address in the overlay, the record's routine where the record names it):
 *   $20  $C271  StartFrameByArgSet6_18DD (stage 2 secret's $20, byte for byte)
 *   $22  $C260  LoadRecordAtX80
 *   $24  $B153  ChannelByFrame18DB (the boss, and its woken kind $A4 through the wrap: object/stage16_boss.c)
 *   $25  $BA7D  ShieldOfLeader18DC
 *   $26  $BE4B  LoadSoundByArg18DC
 *   $27  $BD4D  LoadThenList18DC_54D
 *   $28  $BC86  LoadWaver18DC
 *   $29  $BAD0  CheckedJump18DC2D0
 *   $2A  $BBC2  LoadScatterByArg18DC
 *   $2B  $C134  JumpByStateTable18DD134 (the shade over the screen: object/stage16_shade.c)
 *   $2C  $BEA2  LoadAngleByArg18DC
 *   $2D  $BF10  LoadAimByFacing18DC
 *   $2E  $BF94  LoadRandomUp18DC
 *   $2F  $C017  LoadOrbiter18DD
 *   $30  $AF04  SubStepPickup18DA704
 *   $31  $B09A  FlungObject18DB
 *   $32  $C0D1  BubbleAtRandom18DD
 */
#include <stdio.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/secret_pickup.h"
#include "object/stage16.h"
#include "object/stage16_boss.h"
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
        fprintf(stderr, "rondo: object kind $%02X is not converted yet (stage 16's dispatch): a stand-in does nothing\n", kind);
    }
}

/*
 * @routine 18D9:313 DispatchByKind18D9 (the table is at $AAD5; kind 0 does nothing; the same bytes as 1019:313)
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
    /* the common objects, as stage 10's (the bytes at $A329 to $A81D and $A92E to $AA35 are the same in this copy) */
    case 0x01: item_step_release_on_hit(slot); break;
    case 0x02: object_clear(slot); break;
    case 0x03: item_hurt_check_then_jump_by_state(slot, stage1_item_effect); break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x17: stage2_kind_17(slot); break;   /* @routine 18DA:01D TilePieceObject18DA: stage 2's, byte for byte but for its tables */
    case 0x1A: item_start_thrown(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x1F: item_score_marker(slot); break;
    case 0x19: object_kind_19(slot); break;   /* the stage's gate: the stage overlay's code at $9CCD (the secret routes' copy) */
    /* the stage objects that wait for a hit: the stage overlay's code at $8AA4 and $8AFC, stage 2's bytes */
    case 0x21: stage2_kind_27(slot); break;
    case 0x23: stage2_kind_28(slot); break;
    /* the overlay's empty handler (the table names $AB39, an RTS) */
    case 0x14: case 0x15: case 0x16: case 0x18:
        break;
    case 0x20: stage2s_kind_20(slot); break;
    case 0x22: stage16_kind_22(slot); break;
    case 0x24: stage16_kind_24(slot); break;   /* also $A4 */
    case 0x25: stage16_kind_25(slot); break;
    case 0x26: stage16_kind_26(slot); break;
    case 0x27: stage16_kind_27(slot); break;
    case 0x28: stage16_kind_28(slot); break;
    case 0x29: stage16_kind_29(slot); break;
    case 0x2A: stage16_kind_2a(slot); break;
    case 0x2B: stage16_kind_2b(slot); break;
    case 0x2C: stage16_kind_2c(slot); break;
    case 0x2D: stage16_kind_2d(slot); break;
    case 0x2E: stage16_kind_2e(slot); break;
    case 0x2F: stage16_kind_2f(slot); break;
    case 0x30: secret_pickup(slot, OVERLAY_SECTOR_18D9); break;
    case 0x31: secret_piece(slot, OVERLAY_SECTOR_18D9); break;
    case 0x32: stage16_kind_32(slot); break;
    default: unconverted(slot); break;
    }
}

const ObjectStage stage16_objects = { OVERLAY_SECTOR_18D9, dispatch };
STATE_TARGET(stage16_objects);
