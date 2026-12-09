/*
 * ending_tables.c: the readers of the ending's overlay's tables (ending_tables.h), over the tables as the game holds them
 * (ending_data.h, written by tools/tablegen). Each indexes as the original's code did.
 */
#include "data/ending_data.h"
#include "data/ending_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

/* ---- the generated tables ---- */

const CutsceneStep *ending_script(void)
{
    return ending_data.script;
}

/* The word at twice the list number in a byte: the lists the ending plays are the only ones there. */
FrameList ending_frame_list(unsigned list)
{
    FrameList l;

    list = fault_index("ending_frame_list", "frame list", list, ENDING_LISTS);
    l = ending_data.lists[list];
    if (!l) {
        fault("ending_frame_list", "frame list", list, ENDING_LISTS);
        l = no_list;
    }
    return l;
}

/* A byte pair for each state of the credit object, 1 to 9. */
uint8_t ending_credit_scroll_x(unsigned state)
{
    return ending_data.credit_scroll_x[fault_index("ending_credit_scroll_x", "state less 1", state - 1u, ENDING_CREDIT_STATES)];
}

uint8_t ending_credit_scroll_y(unsigned state)
{
    return ending_data.credit_scroll_y[fault_index("ending_credit_scroll_y", "state less 1", state - 1u, ENDING_CREDIT_STATES)];
}

/* The falling pieces are the objects the script places with kind $1E: objects 0 to 4. */
int16_t ending_piece_speed(unsigned object)
{
    object = fault_index("ending_piece_speed", "falling piece", object, ENDING_FALLING_PIECES);
    return ending_data.piece_speeds[object];
}

uint8_t ending_piece_attribute(unsigned index)
{
    index = fault_index("ending_piece_attribute", "falling piece attribute", index, 2u);
    return ending_data.piece_attributes[index];
}

/* The scattered pieces are the objects $10 to $2E. */
uint8_t ending_scatter_x(unsigned piece)
{
    return ending_data.scatter_x[fault_index("ending_scatter_x", "piece less $10", piece - ENDING_PIECE_FIRST, ENDING_PIECES)];
}

uint8_t ending_scatter_y(unsigned piece)
{
    return ending_data.scatter_y[fault_index("ending_scatter_y", "piece less $10", piece - ENDING_PIECE_FIRST, ENDING_PIECES)];
}

int16_t ending_fly_speed(unsigned axis, unsigned argument)
{
    argument = fault_index("ending_fly_speed", "start argument", argument, ENDING_FLY_ARGUMENTS);
    return ending_data.fly_speeds[data_index(axis, 2u, __func__)][argument];
}

/* ---- the palette effects' lists and the video-memory lists ---- */

/* The lists a reader gives for one the tables have none of: no entries. */
static const EffectPaletteList no_effect_list = { 0 };
static const EffectFadeList no_fade_list = { 0 };
static const OverlayCopyList no_copy_list = { 0 };

const EffectPaletteList *ending_effect_list(uint8_t list)
{
    const EffectPaletteList *l = list < ENDING_EFFECT_LISTS ? ending_data.effect_lists[list] : 0;

    if (!l) {
        fault("ending_effect_list", "palette effect list", list, ENDING_EFFECT_LISTS);
        l = &no_effect_list;
    }
    return l;
}

const EffectFadeList *ending_effect_fade_list(uint8_t list)
{
    const EffectFadeList *l = list < ENDING_EFFECT_LISTS ? ending_data.fade_lists[list] : 0;

    if (!l) {
        fault("ending_effect_fade_list", "palette fade list", list, ENDING_EFFECT_LISTS);
        l = &no_fade_list;
    }
    return l;
}

/*
 * @routine 0111:142 VramListFromTableB
 * WHAT IT DOES: A video-memory list by number (below $80 from the table the word at $9802 names; the ending starts none from $80).
 */
VramPieceList ending_vram_list(uint8_t number)
{
    VramPieceList l;

    l.busy = l.idle = 0;
    if (number < ENDING_EFFECT_LISTS)
        l = ending_data.vram_lists[number];
    if (!l.busy) {
        fault("ending_vram_list", "video-memory list", number, ENDING_EFFECT_LISTS);
        l.idle = 0;                     /* no pieces: vram_pieces_run puts nothing */
    }
    return l;
}

/*
 * @routine 0111:018 RunListChannel0111 (its table of kind 3's lists)
 * WHAT IT DOES: The list of copies a kind 3 channel's list number names: the word table at $829F, which holds one list.
 */
const OverlayCopyList *ending_copy_list(uint8_t list)
{
    const OverlayCopyList *l = list < ENDING_COPY_LISTS ? ending_data.copy_lists[list] : 0;

    if (!l) {
        fault("ending_copy_list", "copy list", list, ENDING_COPY_LISTS);
        l = &no_copy_list;
    }
    return l;
}
