/*
 * stage5_extra_tables.c: the tables of stage 5's kinds $27 and $2D (stage5_extra_tables.h), at the addresses the original's code
 * read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage5_extra_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

#define THROW_SPEEDS 0xBC64u            /* eight bytes a kind: by facing, X then Y speed, words */
#define THROW_LISTS 0xBCD1u             /* words: a list's address by the kind */
#define FOLLOWER_BOXES 0xC71Bu          /* four bytes a box: X and Y offsets, half width and height */

static const uint8_t *throw_row(unsigned kind, unsigned facing_left)
{
    return overlay_bytes(THROW_SPEEDS) + (uint8_t)((kind << 3) + (facing_left << 2));
}

int16_t stage5_throw_vx(unsigned kind, unsigned facing_left) { return (int16_t)word_of(throw_row(kind, facing_left)); }
int16_t stage5_throw_vy(unsigned kind, unsigned facing_left) { return (int16_t)word_of(throw_row(kind, facing_left) + 2); }

const uint8_t *stage5_throw_list(unsigned kind)
{
    return overlay_bytes(word_of(overlay_bytes(THROW_LISTS) + (uint8_t)(kind << 1)));
}

Stage5ExtraBox stage5_follower_box(unsigned n)
{
    const uint8_t *r = overlay_bytes(FOLLOWER_BOXES) + (uint8_t)(n << 2);
    Stage5ExtraBox box = { r[0], r[1], r[2], r[3] };

    return box;
}
