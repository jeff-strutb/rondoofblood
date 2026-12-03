/*
 * stage12_dissolve.c: the dissolve the lead's death (kind $2C) and the second walking boss's death (kind $37) wear their patterns
 * away with, the overlay's two routines at $AB3A and $AB65 (the same bytes as the secret route's, as in stage12s_boss.c), written
 * from the assembly (asm/rondo/object/dissolve_b.s) and checked against the overlay's bytes on the disc.
 */
#include "object/stage12_more.h"
#include "video/video.h"

/*
 * @routine 12DA:33A DissolveMask12DA33A
 * @routine 12DA:365 DissolveWords12DA365
 * WHAT IT DOES: The step's high nibble names a row (0 to 3) and its low nibble a bit (0 to 15). Of each pattern from `first` up to
 * `end` less one, of its 64 words every fourth one from that row is ANDed with the mask that has that bit clear.
 * WAITS: no.
 */
void stage12_dissolve_step(Stage12PatternWord word_of, unsigned first, unsigned end, uint8_t step)
{
    unsigned row = step >> 4;
    uint16_t mask = (uint16_t)~(1u << (step & 0x0Fu));

    for (unsigned pattern = first; pattern < end; pattern++) {
        for (unsigned n = 0; n < STAGE12_PATTERN_WORDS; n++) {
            TileWord at;
            uint16_t word;

            if ((n & 3u) != row)
                continue;
            at = word_of(pattern, n);
            word = (uint16_t)(tile_word(at.tile, at.word) & mask);
            tile_words_put(at.tile, at.word, &word, 1);
        }
    }
}
