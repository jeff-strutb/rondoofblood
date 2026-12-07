/*
 * stage2.c: stage 2's object overlay (the record's sector 0519 set): the dispatch by kind of its table at $AB3A, which names
 * the same common objects as stage 1's (the candle, the things an enemy drops, the debris, the thrown item, the score marker) and
 * the stage's own kinds. The table's addresses are entries $01 to $50 (80 entries, read from the disc: the remaining words of the
 * 128 are not addresses); every one of the 80 has its case below.
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"
#include "object/gate.h"
#include "object/stage2.h"
#include "object/stage2_a.h"
#include "object/stage2_b.h"
#include "object/stage2_c.h"
#include "system/dev_state.h"

/*
 * @routine 0519:313 DispatchByKind0519 (the table is at $AB3A in every copy; kind 0 does nothing)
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
    /* the common objects, as stage 1's */
    case 0x01: item_step_release_on_hit(slot); break;
    case 0x02: object_clear(slot); break;
    case 0x03: item_hurt_check_then_jump_by_state(slot, stage1_item_effect); break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x1A: item_start_thrown(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x1F: item_score_marker(slot); break;
    /* slice A: the kinds of the objects' overlay at 051B to 051C */
    case 0x21: stage2_kind_21(slot); break;
    case 0x22: stage2_kind_22(slot); break;
    case 0x24: stage2_kind_24(slot); break;
    case 0x25: stage2_kind_25(slot); break;
    case 0x30: stage2_kind_30(slot); break;
    case 0x31: stage2_kind_31(slot); break;
    case 0x32: stage2_kind_32(slot); break;
    case 0x33: stage2_kind_33(slot); break;
    case 0x3D: stage2_kind_3d(slot); break;
    case 0x43: stage2_kind_43(slot); break;
    case 0x45: stage2_kind_45(slot); break;
    case 0x46: stage2_kind_46(slot); break;
    case 0x48: stage2_kind_48(slot); break;
    case 0x4E: stage2_kind_4e(slot); break;
    /* slice B: the kinds of the objects' overlay at 051D to 051E (C000 to C829) */
    case 0x20: stage2_kind_20(slot); break;
    case 0x29: stage2_kind_29(slot); break;
    case 0x2A: stage2_kind_2a(slot); break;
    case 0x2B: stage2_kind_2b(slot); break;
    case 0x34: stage2_kind_34(slot); break;
    case 0x3E: stage2_kind_3e(slot); break;
    case 0x3F: stage2_kind_3f(slot); break;
    case 0x40: stage2_kind_40(slot); break;
    case 0x41: stage2_kind_41(slot); break;
    case 0x44: stage2_kind_44(slot); break;
    case 0x4C: stage2_kind_4c(slot); break;
    case 0x4F: stage2_kind_4f(slot); break;
    case 0x50: stage2_kind_50(slot); break;
    case 0x27: stage2_kind_27(slot); break;
    case 0x28: stage2_kind_28(slot); break;
    /* slice C: the pieces, bubbles, segmented creature, its shots and the flying head (stage2_c*.c) */
    case 0x2C: stage2_kind_2c(slot); break;
    case 0x2D: stage2_kind_2d(slot); break;
    case 0x2E: stage2_kind_2e(slot); break;
    case 0x2F: stage2_kind_2f(slot); break;
    case 0x35: stage2_kind_35(slot); break;
    case 0x3A: stage2_kind_3a(slot); break;
    case 0x3B: stage2_kind_3b(slot); break;
    case 0x3C: stage2_kind_3c(slot); break;
    case 0x42: stage2_kind_42(slot); break;
    case 0x49: stage2_kind_49(slot); break;
    case 0x4A: stage2_kind_4a(slot); break;
    case 0x4B: stage2_kind_4b(slot); break;
    case 0x4D: stage2_kind_4d(slot); break;
    /* the tile piece and the gate */
    case 0x17: stage2_kind_17(slot); break;
    case 0x19: object_kind_19(slot); break;
    /* the entries $14, $15, $16, $18, $23, $26, $36 to $39 and $47 of the table all name $ABDA, the overlay's empty handler (its byte is
       $60, RTS, in data/s00515_0C.bin at offset $2BDA) */
    case 0x14: case 0x15: case 0x16: case 0x18: case 0x23: case 0x26:
    case 0x36: case 0x37: case 0x38: case 0x39: case 0x47:
        break;
    default:     /* the table's addresses end at entry $50 (proof in the header): any other entry would have run bytes that are not code */
        fprintf(stderr, "rondo: stage2 dispatch: %u is past its table of 80 entries ($01 to $50)\n", (unsigned)(entry));
        exit(1);
        break;
    }
}

const ObjectStage stage2_objects = { OBJECT_TABLES_STAGE2, dispatch };
STATE_TARGET(stage2_objects);
