/*
 * stage1.c: stage 1's object overlay: the sector 0259 set's tables and the dispatch by kind of its table at $AB3A (the
 * record's DispatchByKind0259). The kinds named there are converted as stage 1's stream and play need them (the stream
 * of stage 1 spawns kinds $20 to $27 and $2C); the rest print their number once on stderr and do nothing.
 */
#include <stdio.h>

#include "object/gate.h"
#include "object/object.h"
#include "object/stage2.h"
#include "system/dev_state.h"

#define KINDS 256u

/* stage1_end.c */
void stage1_kind_2b(unsigned slot);
void stage1_kind_2d(unsigned slot);

static void unconverted(unsigned slot)
{
    static uint8_t said[KINDS];
    uint8_t kind = g.objects[slot].kind;

    if (!said[kind]) {
        said[kind] = 1;
        fprintf(stderr, "rondo: object kind $%02X is not converted yet (stage 1's dispatch): a stand-in does nothing\n", kind);
    }
}

/*
 * @routine 0259:313 DispatchByKind0259
 * WHAT IT DOES: Sends an object to the code its kind names (the overlay's table holds one address per kind, kind 1 first);
 * kind 0 does nothing.
 * WAITS: no.
 */
static void dispatch(unsigned slot)
{
    /* the table is indexed by the kind less one, doubled in a byte: a kind from $81 on goes round to the table's start again */
    unsigned kind = g.objects[slot].kind;
    unsigned entry = kind == 0 ? 0 : ((kind - 1u) & 0x7Fu) + 1u;

    switch (entry) {
    case 0: break;
    case 0x01: item_step_release_on_hit(slot); break;
    case 0x02: object_clear(slot); break;                /* @routine 0259:36A StageObjectRemove */
    case 0x03: item_hurt_check_then_jump_by_state(slot, stage1_item_effect); break;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13:
        item_run_state(slot, stage1_item_effect, stage1_item_flash_end);
        break;
    case 0x14: case 0x15: case 0x16: case 0x18: break;   /* the overlay's empty handler (the table names $ABA5) */
    case 0x17: stage2_kind_17(slot); break;   /* @routine 025A:01D: stage 2's TilePieceObject051A, byte for byte but for its tables */
    case 0x19: object_kind_19(slot); break;
    case 0x1A: item_start_thrown(slot); break;
    case 0x1F: item_score_marker(slot); break;
    case 0x1B: case 0x1C: case 0x1D: case 0x1E: object_kind_debris(slot); break;
    case 0x20: object_kind_20(slot); break;
    case 0x21: object_kind_21(slot); break;
    case 0x22: object_kind_22(slot); break;
    case 0x23: object_kind_23(slot); break;
    case 0x24: object_kind_24(slot); break;
    case 0x25: object_kind_25(slot); break;
    case 0x26: object_kind_26(slot); break;
    case 0x27: object_kind_27(slot); break;
    case 0x28: object_kind_28(slot); break;
    case 0x29: object_kind_29(slot); break;
    case 0x2A: object_kind_2a(slot); break;
    case 0x2B: stage1_kind_2b(slot); break;
    case 0x2C: object_kind_2c(slot); break;
    case 0x2D: stage1_kind_2d(slot); break;
    case 0x2E: object_kind_2e(slot); break;
    case 0x2F: object_kind_2f(slot); break;
    case 0x30: object_kind_30(slot); break;
    case 0x31: object_kind_31(slot); break;
    default: unconverted(slot); break;
    }
}

const ObjectStage stage1_objects = { OVERLAY_SECTOR_0259, dispatch };
STATE_TARGET(stage1_objects);
