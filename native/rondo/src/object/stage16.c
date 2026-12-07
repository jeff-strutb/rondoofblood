/*
 * stage16.c: stage 16's object overlay: the dispatch by kind (kinds $01 to $32), which names the same common objects as stage 10's,
 * the gate, the stage objects that wait for a hit, the secret routes' pickup and the piece it sends, and the stage's own kinds.
 * A kind past the table's last entry ($32) stops the run with a message.
 *
 * The stage's own kinds (kind, the record's routine where the record names it):
 *   $20  StartFrameByArgSet6_18DD
 *   $22  LoadRecordAtX80
 *   $24  ChannelByFrame18DB (the boss, and its woken kind $A4 through the wrap: object/stage16_boss.c)
 *   $25  ShieldOfLeader18DC
 *   $26  LoadSoundByArg18DC
 *   $27  LoadThenList18DC_54D
 *   $28  LoadWaver18DC
 *   $29  CheckedJump18DC2D0
 *   $2A  LoadScatterByArg18DC
 *   $2B  JumpByStateTable18DD134 (the shade over the screen: object/stage16_shade.c)
 *   $2C  LoadAngleByArg18DC
 *   $2D  LoadAimByFacing18DC
 *   $2E  LoadRandomUp18DC
 *   $2F  LoadOrbiter18DD
 *   $30  SubStepPickup18DA704
 *   $31  FlungObject18DB
 *   $32  BubbleAtRandom18DD
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/secret_pickup.h"
#include "object/stage16.h"
#include "object/stage16_boss.h"
#include "object/stage2.h"
#include "object/stage2s.h"
#include "system/dev_state.h"

#define LAST_ENTRY 0x32u   /* the table holds 50 words, kinds $01 to $32; the next words are $0060 and $0100, not code */

/*
 * @routine 18D9:000 RunObjects18D9 (kind 0 does nothing)
 * WHAT IT DOES: Sends an object to the code its kind names (the overlay's table holds one address per kind, kind 1 first).
 * WAITS: no.
 */
static void dispatch(unsigned slot)
{
    /* the original indexes its table by the kind less one, doubled in a byte (object_loop.c RunObjects18D9: the dispatch by kind is this
       overlay's own code): a kind from $81 on goes round to the table's start again, as the case $24 notes */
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
    case 0x17: stage2_kind_17(slot); break;   /* @routine 18DA:01D TilePieceObject18DA */
    case 0x1A: item_start_thrown(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x1F: item_score_marker(slot); break;
    case 0x19: object_kind_19(slot); break;   /* the stage's gate */
    /* the stage objects that wait for a hit */
    case 0x21: stage2_kind_27(slot); break;
    case 0x23: stage2_kind_28(slot); break;
    /* the overlay's empty handler (the table names an RTS for these entries) */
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
    case 0x30: secret_pickup(slot, OBJECT_TABLES_STAGE16); break;
    case 0x31: secret_piece(slot, OBJECT_TABLES_STAGE16); break;
    case 0x32: stage16_kind_32(slot); break;
    default:
        /* entry $33 and up: the table (kinds $01 to $32) ends at kind $32, and the words after it are not code */
        fprintf(stderr, "rondo: stage 16 dispatch: kind $%02X (table entry $%02X) is past the table's last entry $%02X\n", kind, entry, LAST_ENTRY);
        exit(1);
    }
}

const ObjectStage stage16_objects = { OBJECT_TABLES_STAGE16, dispatch };
STATE_TARGET(stage16_objects);
