#!/usr/bin/env python3
"""gen_fieldmap.py: native/checks/state_fields.csv as C, for mapping the machine's memory to `g` and back.

Each row of the CSV is one field of `g` (system/state.h), where it lay in the original's RAM, and how:

    field,address,size,bank,count,stride,order

`field` is a path in `g`; `[]` is the element of the array or record array it follows (objects[].kind is
g.objects[i].kind). With no `[]` and a count over 1 the field is an array (g.random[i]). `size` is the bytes the
original held one element in (1, or 2 and 3 for a value it held as separate bytes, `order` le or be), and `stride` the
bytes from one element to the next. Nothing in the harness names an address except through this table.

The output defines field_table[], and four functions (harness.h): fields_mem_to_g, fields_g_to_mem, fields_mem_image
(both give the same flat image of the mapped bytes, field after field, element after element, so two images compare
byte for byte) and fields_describe (an image offset to the field's name). A field whose width in g is less than its
size, or over four bytes, is a compile error here, not a quiet truncation.

    gen_fieldmap.py OUT.c [CSV]
"""
import csv
import os
import sys


def element(path, count):
    """(expression for element i, expression for element 0)"""
    if "[]" in path:
        pre, post = path.split("[]", 1)
        return f"g.{pre}[i]{post}", f"g.{pre}[0]{post}"
    if count > 1:
        return f"g.{path}[i]", f"g.{path}[0]"
    return f"g.{path}", f"g.{path}"


def main():
    out = sys.argv[1]
    here = os.path.dirname(os.path.abspath(__file__))
    csvp = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(here), "state_fields.csv")
    rows = []
    with open(csvp, newline="") as f:
        lines = [ln for ln in f if ln.strip() and not ln.startswith("#")]
    for r in csv.DictReader(lines):
        rows.append((r["field"], int(r["address"], 16), int(r["size"]), int(r["bank"], 16), int(r["count"]),
                     int(r["stride"]), r["order"] == "be"))
    with open(out, "w") as f:
        f.write("/* Written by gen_fieldmap.py from native/checks/state_fields.csv; do not edit. */\n")
        f.write('#include <string.h>\n#include "harness.h"\n#include "system/state.h"\n\n')
        for n, (name, addr, size, bank, count, stride, be) in enumerate(rows):
            e, e0 = element(name, count)
            f.write(f"static void *where_{n}(unsigned i) {{ (void)i; return &{e}; }}\n")
            f.write(f'_Static_assert(sizeof({e0}) >= {size} && sizeof({e0}) <= 4, "{name}: its width in g");\n')
        f.write("\nconst FieldDef field_table[] = {\n")
        for n, (name, addr, size, bank, count, stride, be) in enumerate(rows):
            e0 = element(name, count)[1]
            f.write(f'    {{ "{name}", 0x{addr:04X}, {size}, 0x{bank:02X}, {1 if be else 0}, {count}, {stride}, where_{n}, '
                    f"sizeof({e0}) }},\n")
        f.write("    { 0, 0, 0, 0, 0, 0, 0, 0, 0 }\n};\n")
        f.write(f"const unsigned field_count = {len(rows)};\n")
        f.write(r'''
void fields_g_clear(void)
{
    memset(&g, 0, sizeof g);
}

unsigned fields_image_bytes(void)
{
    unsigned n = 0;

    for (unsigned k = 0; k < field_count; k++)
        n += (unsigned)field_table[k].count * field_table[k].size;
    return n;
}

static uint32_t g_value(const FieldDef *d, unsigned e)
{
    uint32_t v = 0;

    memcpy(&v, d->where(e), d->csize);          /* the host is little-endian */
    return v;
}

void fields_mem_to_g(void)
{
    for (unsigned k = 0; k < field_count; k++) {
        const FieldDef *d = &field_table[k];

        for (unsigned e = 0; e < d->count; e++) {
            uint32_t v = 0;

            for (unsigned b = 0; b < d->size; b++) {
                uint32_t byte = machine_peek(d->bank, (uint16_t)(d->address + e * d->stride + b));

                v |= byte << (8 * (d->big_endian ? d->size - 1 - b : b));
            }
            memcpy(d->where(e), &v, d->csize);
        }
    }
}

void fields_g_to_mem(uint8_t *image)
{
    unsigned at = 0;

    for (unsigned k = 0; k < field_count; k++) {
        const FieldDef *d = &field_table[k];

        for (unsigned e = 0; e < d->count; e++) {
            uint32_t v = g_value(d, e);

            for (unsigned b = 0; b < d->size; b++)
                image[at++] = (uint8_t)(v >> (8 * (d->big_endian ? d->size - 1 - b : b)));
        }
    }
}

void fields_mem_image(uint8_t *image)
{
    unsigned at = 0;

    for (unsigned k = 0; k < field_count; k++) {
        const FieldDef *d = &field_table[k];

        for (unsigned e = 0; e < d->count; e++)
            for (unsigned b = 0; b < d->size; b++)
                image[at++] = machine_peek(d->bank, (uint16_t)(d->address + e * d->stride + b));
    }
}

void fields_describe(unsigned image_offset, char *out, unsigned max)
{
    unsigned at = 0;

    for (unsigned k = 0; k < field_count; k++) {
        const FieldDef *d = &field_table[k];
        unsigned bytes = (unsigned)d->count * d->size;

        if (image_offset < at + bytes) {
            unsigned in = image_offset - at;

            snprintf(out, max, "%s[%u]%s (byte %u of %u)", d->name, in / d->size, d->size > 1 ? "" : "", in % d->size,
                     d->size);
            return;
        }
        at += bytes;
    }
    snprintf(out, max, "(offset %u, outside the map)", image_offset);
}
''')
    print(f"gen_fieldmap: {len(rows)} fields")


if __name__ == "__main__":
    main()
