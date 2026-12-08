/*
 * vram_list.c: the VRAM lists of the scene overlays (src/rondo/system/vram_update.c, the 00C5 build). data/ reads a list and
 * hands over the uploads it comes to (data/video_tables.h); each is a run of map entries or of tile words (video.h). Nothing is
 * written to a port.
 */
#include "data/video_tables.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

/*
 * @routine 00C5:169 VramListRun (a list as the game holds it: data/vram_list.h)
 * WHAT IT DOES: Runs a VRAM list: its pieces for the idle flag's bit 0, each a run of map entries put at the map entry it names
 * (a place at the map's width now) or of tile words put at its tile word; a piece of the kept video memory takes its words from
 * the stage's copy (SaveVramToRam). The generator (tools/tablegen/vram.c classify) puts each piece in the one store its entry
 * writes, and a kept piece is never a map piece.
 */
void vram_pieces_run(VramPieceList list)
{
    const VramPieces *pieces = (g.idle_flag & 1) ? list.idle : list.busy;

    if (!pieces)
        return;
    for (unsigned i = 0; i < pieces->count; i++) {
        const VramPiece *p = &pieces->pieces[i];

        if (p->in_map)
            map_put_row(p->map_place.column, p->map_place.row, p->entries, p->count);
        else
            tile_words_put(p->tile.tile, p->tile.word, p->kept ? stage_kept_vram() + p->kept_from : p->words, p->count);
    }
}
