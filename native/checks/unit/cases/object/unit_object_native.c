/*
 * unit_object_native.c: the native side of unit_object.c's units. Only the native headers are included here.
 */
#include <stdint.h>

#include "object/object.h"
#include "system/state.h"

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
