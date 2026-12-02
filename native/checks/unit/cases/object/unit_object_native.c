/*
 * unit_object_native.c: the native side of unit_object.c's units. Only the native headers are included here.
 */
#include <stdint.h>

#include "data/object_tables.h"
#include "object/object.h"
#include "system/state.h"

uint8_t machine_peek(uint8_t bank, uint16_t addr);      /* the harness's machine: harness.h */

/* The stage's banks as the record's side of the same case holds them (the machine's memory), 8 KB a bank, by the number the scene
   scripts use (the game's RAM banks counted from hex 68). */
#define FIRST_RAM_BANK 0x68u
#define BANK_BYTES 0x2000u
#define BANKS_HELD 0x20u

static const uint8_t *machine_bank(uint8_t bank)
{
    static uint8_t image[BANKS_HELD][BANK_BYTES];
    uint8_t *p = image[bank % BANKS_HELD];

    for (unsigned i = 0; i < BANK_BYTES; i++)
        p[i] = machine_peek((uint8_t)(FIRST_RAM_BANK + bank), (uint16_t)i);
    return p;
}

void native_object_clear(const uint32_t *in, uint32_t *out) { (void)out; object_clear(in[0]); }
void native_object_clear_except_place(const uint32_t *in, uint32_t *out) { (void)out; object_clear_except_place(in[0]); }
void native_object_apply_velocity_x(const uint32_t *in, uint32_t *out) { (void)out; object_apply_velocity_x(in[0]); }
void native_object_apply_velocity_y(const uint32_t *in, uint32_t *out) { (void)out; object_apply_velocity_y(in[0]); }
void native_object_apply_velocity(const uint32_t *in, uint32_t *out) { (void)out; object_apply_velocity(in[0]); }
void native_object_negate_velocity_x(const uint32_t *in, uint32_t *out) { (void)out; object_negate_velocity_x(in[0]); }
void native_object_negate_velocity_y(const uint32_t *in, uint32_t *out) { (void)out; object_negate_velocity_y(in[0]); }

/* in: the source, the destination, the junk, the kind */
void native_object_copy_place(const uint32_t *in, uint32_t *out) { (void)out; object_copy_place(in[0], in[1]); }
void native_object_start_at_place(const uint32_t *in, uint32_t *out)
{
    (void)out;
    object_start_at_place((uint8_t)in[3], in[0], in[1]);
}

/* The slot found, or $FF for none: the record's three ranges are $30-$3F, $20-$3F and $50-$53. */
static void find(uint32_t *out, unsigned first, unsigned end)
{
    int slot = object_find_free(first, end);

    out[0] = slot < 0 ? 0xFF : (uint32_t)slot;
}

void native_object_find_free_30(const uint32_t *in, uint32_t *out) { (void)in; find(out, 0x30, 0x40); }
void native_object_find_free_20(const uint32_t *in, uint32_t *out) { (void)in; find(out, 0x20, 0x40); }
void native_object_find_free_50(const uint32_t *in, uint32_t *out) { (void)in; find(out, 0x50, 0x54); }

/* ---- stage 1's kinds: the slot is the first enemy slot above $30 plus the input; the tables are read from the machine's banks ---- */
#define KIND_SLOT(in0) (0x30u + (in0) % 0x20u)

#define KIND_ADAPTER(name, fn) \
    void name(const uint32_t *in, uint32_t *out) \
    { \
        (void)out; \
        object_tables_bind(machine_bank); \
        fn(KIND_SLOT(in[0])); \
    }

KIND_ADAPTER(native_kind_21, object_kind_21)
KIND_ADAPTER(native_kind_22, object_kind_22)
KIND_ADAPTER(native_kind_23, object_kind_23)
KIND_ADAPTER(native_kind_24, object_kind_24)
KIND_ADAPTER(native_kind_26, object_kind_26)
KIND_ADAPTER(native_kind_28, object_kind_28)
KIND_ADAPTER(native_kind_2a, object_kind_2a)
KIND_ADAPTER(native_kind_2c, object_kind_2c)
KIND_ADAPTER(native_kind_2e, object_kind_2e)
KIND_ADAPTER(native_kind_2f, object_kind_2f)
KIND_ADAPTER(native_kind_30, object_kind_30)
KIND_ADAPTER(native_kind_31, object_kind_31)
