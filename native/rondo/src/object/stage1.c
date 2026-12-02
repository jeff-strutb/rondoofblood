/*
 * stage1.c: stage 1's object overlay: the sector 0259 set's tables and the dispatch by kind of its table at $AB3A (the
 * record's DispatchByKind0259). The kinds named there are converted as stage 1's stream and play need them (the stream
 * of stage 1 spawns kinds $20 to $27 and $2C); the rest print their number once on stderr and do nothing.
 */
#include <stdio.h>

#include "object/object.h"

#define KINDS 256u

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
    case 0x2C: object_kind_2c(slot); break;
    case 0x2E: object_kind_2e(slot); break;
    case 0x2F: object_kind_2f(slot); break;
    case 0x30: object_kind_30(slot); break;
    case 0x31: object_kind_31(slot); break;
    default: unconverted(slot); break;
    }
}

const ObjectStage stage1_objects = { OVERLAY_SECTOR_0259, dispatch };
