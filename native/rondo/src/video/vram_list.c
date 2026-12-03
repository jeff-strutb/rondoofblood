/*
 * vram_list.c: the VRAM lists of the scene overlays (src/rondo/system/vram_update.c, the 00C5 build). data/ reads a list and
 * hands over the uploads it comes to (data/video_tables.h); each is a run of map entries or of tile words (video.h). Nothing is
 * written to a port.
 */
#include "data/video_tables.h"
#include "system/state.h"
#include "video/video.h"

static void upload(const VramUpload *u)
{
    if (u->in_map) {
        map_put_row(u->map.column, u->map.row, u->entries, u->count);
    } else {
        tile_words_put(u->tile.tile, u->tile.word, u->words, u->count);
    }
}

/*
 * @routine 00C5:169 VramListRun
 * @routine 00C5:1CD VramCommandsFetch
 * @routine 00C5:201 VramCommandsNext
 * @routine 00C5:20E VramCommandsRepeat
 * @routine 00C5:22B VramCommandsPairs
 * @routine 00C5:247 VramCommandsAddressAdd
 * @routine 00C5:266 VramCommandsAddress
 * @routine 00C5:27F CopyWordsToVdc
 * WHAT IT DOES: Runs a VRAM list: each entry maps its tile bank, sets the video memory's write address, and copies words
 * or runs a stream of commands, until the list's end.
 * HOW: data/ reads the list (its entries, the streams' commands, the banks the entries name) and gives the uploads in order;
 * each is written to the map or the tiles. The bank byte is lowered by $18 from $28 up to $30 unless the idle flag's bit 0 is set, and a
 * zero one becomes $31 when it is.
 */
void vram_list_run(VramList list)
{
    vram_list_uploads(list, (g.idle_flag & 1) != 0, map_columns(), upload);
}
