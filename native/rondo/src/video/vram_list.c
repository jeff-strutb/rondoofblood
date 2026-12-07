/*
 * vram_list.c: the VRAM lists of the scene overlays (src/rondo/system/vram_update.c, the 00C5 build). data/ reads a list and
 * hands over the uploads it comes to (data/video_tables.h); each is a run of map entries or of tile words (video.h). Nothing is
 * written to a port.
 */
#include <stdio.h>
#include <stdlib.h>

#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define KEPT_WORDS_MAX 0x200u          /* the stage's kept video memory: 512 tile words (system/stage_load.c) */

/*
 * @routine 00C5:169 VramListRun (a list as the game holds it: data/vram_list.h)
 * WHAT IT DOES: Runs a VRAM list: its pieces for the idle flag's bit 0, each a run of map entries put at the map entry it names
 * (a place at the map's width now) or of tile words put at its tile word; a piece of the kept video memory takes its words from
 * the stage's copy (SaveVramToRam).
 */
void vram_pieces_run(VramPieceList list)
{
    static npce_map_entry entries[KEPT_WORDS_MAX];
    const VramPieces *pieces = (g.idle_flag & 1) ? list.idle : list.busy;
    unsigned columns = map_columns();

    if (!pieces)
        return;
    for (unsigned i = 0; i < pieces->count; i++) {
        const VramPiece *p = &pieces->pieces[i];
        const uint16_t *kept = p->kept ? stage_kept_vram() + p->kept_from : NULL;

        if (p->in_map) {
            const npce_map_entry *from = p->entries;

            if (kept) {
                if (p->count > KEPT_WORDS_MAX) {
                    fprintf(stderr, "rondo: vram_pieces_run: kept piece of %u map entries, the limit is %u\n", (unsigned)p->count, KEPT_WORDS_MAX);
                    exit(1);
                }
                for (unsigned w = 0; w < p->count; w++)
                    entries[w] = map_entry_from_word(kept[w]);
                from = entries;
            }
            map_put_row(p->map_entry % columns, p->map_entry / columns, from, p->count);
        } else {
            tile_words_put(p->tile.tile, p->tile.word, kept ? kept : p->words, p->count);
        }
    }
}
