/*
 * stage6.c: stage 6's object overlay (the record's sector 0A99 set): the dispatch by kind of its table at $AB77, which names the
 * same common objects as the other stages (the candle, the things an enemy drops, the debris, the thrown item, the score marker),
 * the gate, the stage objects that wait for a hit, and the stage's own kinds, which are in the files stage6_a*.c (the kinds of
 * stage6.h) and stage6_b_*.c (the kinds of stage6_b.h), one function each. The table has $4E entries; a kind whose entry lies past them stops
 * the game with a message (the original would jump into the bytes that follow the table).
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"
#include "object/gate.h"
#include "object/stage2.h"
#include "object/stage6.h"
#include "object/stage6_b.h"
#include "object/tile_piece.h"
#include "system/dev_state.h"

#define LAST_ENTRY 0x4Eu

/* A kind whose table entry lies past the table's last: the original jumps into the bytes that follow the table. */
static void past_the_table(unsigned slot)
{
    fprintf(stderr, "rondo: stage 6's dispatch table has no entry for object kind $%02X\n", (unsigned)g.objects[slot].kind);
    exit(1);
}

/* A state or substate past its jump table's last entry: the original jumps into the bytes that follow the table. */
void stage6_past_the_table(const char *routine, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: value %u is past the jump table's %u entries\n", routine, value, limit);
    exit(1);
}

/*
 * @routine 0A99:313 DispatchByKind0A99 (the table is at $AB77; kind 0 does nothing)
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
    /* the common objects, as the other stages' */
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
    /* the stage objects that wait for a hit (stage 2's code: the same bytes) */
    case 0x20: stage2_kind_27(slot); break;
    case 0x40: stage2_kind_28(slot); break;
    case 0x42: stage2_kind_28(slot); break;
    /* the stage's gate */
    case 0x19: object_kind_19(slot); break;
    /* the overlay's empty handler (the table names $AC13) */
    case 0x14: case 0x15: case 0x16: case 0x18: case 0x28:
        break;
    /* the stage's own kinds */
    case 0x17: tile_piece_with_debris(slot); break;
    case 0x21: stage6_kind_21(slot); break;
    case 0x22: stage6_kind_22(slot); break;
    case 0x23: stage6_kind_23(slot); break;
    case 0x24: stage6_kind_24(slot); break;
    case 0x25: stage6_kind_25(slot); break;
    case 0x26: stage6_kind_26(slot); break;
    case 0x27: stage6_kind_27(slot); break;
    case 0x29: stage6_kind_29(slot); break;
    case 0x2A: stage6_kind_2a(slot); break;
    case 0x2B: stage6_kind_2b(slot); break;
    case 0x2C: stage6_kind_2c(slot); break;
    case 0x2D: stage6_kind_2d(slot); break;
    case 0x2E: stage6_kind_2e(slot); break;
    case 0x2F: stage6_kind_2f(slot); break;
    case 0x30: stage6_kind_30(slot); break;
    case 0x31: stage6_kind_31(slot); break;
    case 0x32: stage6_kind_32(slot); break;
    case 0x33: stage6_kind_33(slot); break;
    case 0x34: stage6_kind_34(slot); break;
    case 0x35: stage6_kind_35(slot); break;
    case 0x36: stage6_kind_36(slot); break;
    case 0x37: stage6_kind_37(slot); break;
    case 0x38: stage6_kind_38(slot); break;
    case 0x39: stage6_kind_39(slot); break;
    case 0x3A: stage6_kind_3a(slot); break;
    case 0x3B: stage6_kind_3b(slot); break;
    case 0x3C: stage6_kind_3c(slot); break;
    case 0x3D: stage6_kind_3d(slot); break;
    case 0x3E: stage6_kind_3e(slot); break;
    case 0x3F: stage6_kind_3f(slot); break;
    case 0x41: stage6_kind_41(slot); break;
    case 0x43: stage6_kind_43(slot); break;
    case 0x44: stage6_kind_44(slot); break;
    case 0x45: stage6_kind_45(slot); break;
    case 0x46: stage6_kind_46(slot); break;
    case 0x47: break;                           /* the table names a bare return ($B52A) */
    case 0x48: stage6_kind_48(slot); break;
    case 0x49: stage6_kind_49(slot); break;
    case 0x4A: stage6_kind_4a(slot); break;
    case 0x4B: stage6_kind_4b(slot); break;
    case 0x4C: break;                           /* the table names a bare return ($B676) */
    case 0x4D: stage6_kind_4d(slot); break;
    case 0x4E: stage6_kind_4e(slot); break;
    }
}

const ObjectStage stage6_objects = { OBJECT_TABLES_STAGE6, dispatch };
STATE_TARGET(stage6_objects);
