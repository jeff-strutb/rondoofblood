/*
 * standins_done.c: the stage 4 section's lists (expand_stage_lists_e), the sound fade and stop, the stage's clearing of a bit in
 * video memory words, and stage 4's turn at a wall. The scene_overlay_entries routine is defined in menu/overlay.c.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/standins_done_tables.h"
#include "data/system_tables.h"
#include "object/object.h"
#include "object/stage4.h"
#include "object/stage4_s2.h"
#include "player/player_objects.h"
#include "player/player_state.h"
#include "system/state.h"
#include "video/video.h"

#define STAGE_4 4u                      /* the stage index whose overlay (07CD) has the records at $9CDA */
#define KEEP_TRACK_FLAGS 0x18u          /* g.stage_flags: bit 3 (the fade's end sends a sound) and bit 4 (the CD plays on) */

#define BIT_ROWS 4u                     /* the rows one clearing step runs */
#define BIT_ROWS_STEPS 4u               /* the steps the stage's vector at $8009 runs */
#define PAGE_TILES 16u                  /* a page of the stage's picture: 16 tiles, 256 words */
#define PAGE_WORDS (PAGE_TILES * TILE_WORDS)
#define PROGRESS_STEP 0x23u             /* what the progress moves on by after a step */

/*
 * @routine 024F:277 ExpandStageListsE (07CF:277)
 * WHAT IT DOES: Builds the stage's list buffer from the record of the current stage section (g.section_index), with stage 4's
 * overlay's table of records (the one at $9CDA): the record's first eight bytes, then runs of one value stored at the places the
 * record names. Always stage 4's records, whatever the stage index holds: it is the code of that overlay.
 * WAITS: no.
 */
void expand_stage_lists_e(void)
{
    stage_lists_expand(STAGE_4, g.section_index);
}

/*
 * @routine 0045:587 FadeAndStopSound
 * WHAT IT DOES: Fades the CD audio out, unless bit 3 or bit 4 of g.stage_flags says the stage's track goes on, and stops the sound
 * with SoundCommand $FF, running into SoundCommandStop at 69:5592 (not SoundStopAll).
 * WAITS: no.
 */
void fade_and_stop_sound(void)
{
    if ((g.stage_flags & KEEP_TRACK_FLAGS) == 0)
        music_fade(MUSIC_FADE_CD_SHORT);
    sound_command_stop();
}

/* One pattern word ANDed with `mask`, in place: word `word` of tile `tile` read and written back. */
static void and_tile_word(unsigned tile, unsigned word, uint16_t mask)
{
    uint16_t value;

    if (tile >= TILE_COUNT) {
        fprintf(stderr, "rondo: stage_clear_bit_rows: tile %u, the store has %u\n", tile, (unsigned)TILE_COUNT);
        exit(1);
    }
    value = (uint16_t)(tile_word(tile, word) & mask);
    tile_words_put(tile, word, &value, 1);
}

/*
 * @routine 024F:2D9 ClearStageBitRowsFour (the stage overlay's vector at $8009; 024F:2DF ClearStageBitRows is each of its four steps)
 * @routine 05BF:2DF ClearStageBitRowsLong
 * WHAT IT DOES: Clears one bit of four pattern words in each of four steps, and moves the progress on. A step's bit is the
 * low nibble of the progress (the mask by entry of data/: bit 7 down to 0 of the word's low byte for entries 0 to 7, then of its
 * high byte); the high nibble of the progress is added to the word's place in its page of 16 tiles (256 words), the carry out of the
 * page not kept, and the four words are that place and the three tiles on, within the page (a page's place wraps at its end). After
 * each step the progress goes on by $23. Returns the progress after the fourth step: the progress plus $8C.
 * WAITS: no.
 */
uint8_t stage_clear_bit_rows_at(TileWord place, uint8_t progress)
{
    unsigned page_first = place.tile - place.tile % PAGE_TILES;

    for (unsigned step = 0; step < BIT_ROWS_STEPS; step++) {
        uint16_t mask = stage_clear_bit_mask(progress & 0x0Fu);
        /* the word's place in its page, counted in words, moved on by the progress's high nibble and wrapped in the page */
        unsigned in_page = ((place.tile % PAGE_TILES) * TILE_WORDS + place.word + (progress >> 4)) % PAGE_WORDS;

        for (unsigned row = 0; row < BIT_ROWS; row++) {
            and_tile_word(page_first + in_page / TILE_WORDS, in_page % TILE_WORDS, mask);
            in_page = (in_page + TILE_WORDS) % PAGE_WORDS;
        }
        progress = (uint8_t)(progress + PROGRESS_STEP);
    }
    return progress;
}

/*
 * @routine 07DA:235 BounceOffWallsHigh07DA
 * WHAT IT DOES: Moves along X; when the floor probe (request 9, the probe height `flip_mask`, which the original keeps in the sprite
 * flip mask byte) finds no floor bit in the column the object moves to, or the wall probe (request 2) finds a wall ahead, turns the
 * object round (its X speed negated) and moves it again. True when it turned.
 * HOW: The same bytes as BounceAtWalls (0A9A:33A, stage 6's and stage 8's copies), so it is that routine with this height. The
 * record's C for 07DA reads as the reverse (it turns when the floor bit is set); the assembly branches on a zero floor bit to the
 * turn, as BounceAtWalls does.
 * WAITS: no.
 */
bool stage4_bounce_off_walls_high(unsigned slot, uint8_t flip_mask)
{
    return object_bounce_at_walls(slot, flip_mask);
}
