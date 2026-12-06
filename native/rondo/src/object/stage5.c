/*
 * stage5.c: zStage 5's object overlay (the record's sector 0939 set, files stage05_objects_a to _e and
 * enemies_stage05_temp): the dispatch by kind of its table at $AB3A, which names the same common objects as stage 1's and 2's
 * (the candle, the things an enemy drops, the debris, the thrown item, the score marker), the two trigger objects of the
 * stage overlay (the same code as stage 2's) and the stage's own kinds. A kind not converted yet prints its number once on
 * stderr and does nothing.
 */
#include <stdio.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage5.h"
#include "object/stage5_a.h"
#include "object/stage5_b1.h"
#include "object/stage5_b2.h"
#include "object/stage5_c.h"
#include "object/stage5_d.h"
#include "system/dev_state.h"

/* stage5_extra.c */
void stage5_kind_27(unsigned slot);
void stage5_kind_2d(unsigned slot);

#define KINDS 256u

static void unconverted(unsigned slot)
{
    static uint8_t said[KINDS];
    uint8_t kind = g.objects[slot].kind;

    if (!said[kind]) {
        said[kind] = 1;
        fprintf(stderr, "rondo: object kind $%02X is not converted yet (stage 5's dispatch): a stand-in does nothing\n", kind);
    }
}

/*
 * @routine 0939:313 DispatchByKind0939 (the table is at $AB3A in every copy; kind 0 does nothing)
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
    /* the common objects, as stage 1's and 2's */
    case 0x01: item_step_release_on_hit(slot); break;
    case 0x02: object_clear(slot); break;
    case 0x03: item_hurt_check_then_jump_by_state(slot, stage1_item_effect); break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x1A: item_start_thrown(slot); break;
    case 0x19: object_kind_19(slot); break;   /* the stage's gate, as stage 1's and 2's (the code at $99BB, the same bytes) */
    case 0x27: stage5_kind_27(slot); break;
    case 0x2D: stage5_kind_2d(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x1F: item_score_marker(slot); break;
    /* the stage overlay's two trigger objects: the same bytes as stage 2's (sectors 092E and 050E) */
    case 0x23: stage2_kind_27(slot); break;
    case 0x25: stage2_kind_28(slot); break;
    /* stage05_objects_b: kinds $26 to $2E */
    /* piece A: the tile piece, the pictures, walls, columns, stones, banner, backdrop, platform and exit */
    case 0x17: stage5_kind_17(slot); break;
    case 0x20: stage5_kind_20(slot); break;
    case 0x21: stage5_kind_21(slot); break;
    case 0x22: stage5_kind_22(slot); break;
    case 0x24: stage5_kind_24(slot); break;
    case 0x29: stage5_kind_29(slot); break;
    case 0x31: stage5_kind_31(slot); break;
    case 0x32: stage5_kind_32(slot); break;
    case 0x33: stage5_kind_33(slot); break;
    case 0x34: stage5_kind_34(slot); break;
    case 0x35: stage5_kind_35(slot); break;
    case 0x37: stage5_kind_37(slot); break;
    case 0x3A: stage5_kind_3a(slot); break;
    case 0x40: stage5_kind_40(slot); break;
    case 0x42: stage5_kind_42(slot); break;
    case 0x43: stage5_kind_43(slot); break;
    case 0x44: stage5_kind_44(slot); break;
    case 0x47: stage5_kind_47(slot); break;
    case 0x26: stage5_kind_26(slot); break;
    case 0x28: stage5_kind_28(slot); break;
    case 0x2A: stage5_kind_2a(slot); break;
    case 0x2B: stage5_kind_2b(slot); break;
    case 0x2C: stage5_kind_2c(slot); break;
    case 0x2E: stage5_kind_2e(slot); break;
    /* stage05_objects_c: kinds $2F $36 $38; stage05_objects_d: kinds $39 $3B $3C $41 */
    case 0x2F: stage5_kind_2f(slot); break;
    case 0x36: stage5_kind_36(slot); break;
    case 0x38: stage5_kind_38(slot); break;
    case 0x39: stage5_kind_39(slot); break;
    case 0x3B: stage5_kind_3b(slot); break;
    case 0x3C: stage5_kind_3c(slot); break;
    case 0x41: stage5_kind_41(slot); break;
    /* stage05_objects_e: the lift platform, drops, doors and fish */
    case 0x30: stage5_kind_30(slot); break;
    case 0x3D: stage5_kind_3d(slot); break;
    case 0x3E: stage5_kind_3e(slot); break;
    case 0x3F: stage5_kind_3f(slot); break;
    case 0x45: stage5_kind_45(slot); break;
    case 0x46: stage5_kind_46(slot); break;
    case 0x48: stage5_kind_48(slot); break;
    case 0x49: stage5_kind_49(slot); break;
    /* the overlay's empty handler (the table names $ABCC) */
    case 0x14: case 0x15: case 0x16: case 0x18: break;
    default: unconverted(slot); break;
    }
}

const ObjectStage stage5_objects = { OVERLAY_SECTOR_0939, dispatch };
STATE_TARGET(stage5_objects);
