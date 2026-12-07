/*
 * ending_tables.c: the readers of the ending's overlay's tables (ending_tables.h), over the tables as the game holds them
 * (ending_data.h, written by tools/tablegen). Each indexes as the original's code did.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/ending_data.h"
#include "data/ending_tables.h"
#include "data/data_internal.h"

/* ---- the generated tables ---- */

const CutsceneStep *ending_script(void)
{
    return ending_data.script;
}

/* The word at twice the list number in a byte: the lists the ending plays are the only ones there. */
FrameList ending_frame_list(unsigned list)
{
    FrameList l;

    if ((list) >= ENDING_LISTS) {
        fprintf(stderr, "rondo: the ending has no frame list %u (past its %u)\n", list, ENDING_LISTS);
        exit(1);
    }
    l = ending_data.lists[list];
    if (!l) {
        fprintf(stderr, "rondo: the ending has no frame list %u\n", list);
        exit(1);
    }
    return l;
}

/* A byte pair for each state of the credit object, 1 to 9. */
uint8_t ending_credit_scroll_x(unsigned state)
{
    if (state < 1 || state > ENDING_CREDIT_STATES) {
        fprintf(stderr, "rondo: the ending has no credit scroll for state %u\n", state);
        exit(1);
    }
    return ending_data.credit_scroll_x[state - 1];
}

uint8_t ending_credit_scroll_y(unsigned state)
{
    if (state < 1 || state > ENDING_CREDIT_STATES) {
        fprintf(stderr, "rondo: the ending has no credit scroll for state %u\n", state);
        exit(1);
    }
    return ending_data.credit_scroll_y[state - 1];
}

/* The falling pieces are the objects the script places with kind $1E: objects 0 to 4. */
int16_t ending_piece_speed(unsigned object)
{
    if (object >= ENDING_FALLING_PIECES) {
        fprintf(stderr, "rondo: the ending has no falling piece %u\n", object);
        exit(1);
    }
    return ending_data.piece_speeds[object];
}

uint8_t ending_piece_attribute(unsigned index)
{
    if (index >= 2u) {
        fprintf(stderr, "rondo: the ending has no falling piece attribute %u\n", index);
        exit(1);
    }
    return ending_data.piece_attributes[index];
}

/* The scattered pieces are the objects $10 to $2E. */
uint8_t ending_scatter_x(unsigned piece)
{
    if (piece < ENDING_PIECE_FIRST || piece - ENDING_PIECE_FIRST >= ENDING_PIECES) {
        fprintf(stderr, "rondo: the ending has no scattered piece %u\n", piece);
        exit(1);
    }
    return ending_data.scatter_x[piece - ENDING_PIECE_FIRST];
}

uint8_t ending_scatter_y(unsigned piece)
{
    if (piece < ENDING_PIECE_FIRST || piece - ENDING_PIECE_FIRST >= ENDING_PIECES) {
        fprintf(stderr, "rondo: the ending has no scattered piece %u\n", piece);
        exit(1);
    }
    return ending_data.scatter_y[piece - ENDING_PIECE_FIRST];
}

int16_t ending_fly_speed(unsigned axis, unsigned argument)
{
    if (argument >= ENDING_FLY_ARGUMENTS) {
        fprintf(stderr, "rondo: the ending has no fly-off for start argument %u\n", argument);
        exit(1);
    }
    return ending_data.fly_speeds[data_index(axis, 2u, __func__)][argument];
}

/* ---- the palette effects' lists and the video-memory lists ---- */

static void missing(const char *what, uint8_t list)
{
    fprintf(stderr, "rondo: the ending has no %s list %u\n", what, list);
    exit(1);
}

const EffectPaletteList *ending_effect_list(uint8_t list)
{
    const EffectPaletteList *l = list < ENDING_EFFECT_LISTS ? ending_data.effect_lists[list] : 0;

    if (!l)
        missing("palette effect", list);
    return l;
}

const EffectFadeList *ending_effect_fade_list(uint8_t list)
{
    const EffectFadeList *l = list < ENDING_EFFECT_LISTS ? ending_data.fade_lists[list] : 0;

    if (!l)
        missing("palette fade", list);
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
    if (!l.busy)
        missing("video-memory", number);
    return l;
}

/*
 * @routine 0111:018 RunListChannel0111 (its table of kind 3's lists)
 * WHAT IT DOES: The list of copies a kind 3 channel's list number names: the word table at $829F, which holds one list.
 */
const OverlayCopyList *ending_copy_list(uint8_t list)
{
    const OverlayCopyList *l = list < ENDING_COPY_LISTS ? ending_data.copy_lists[list] : 0;

    if (!l)
        missing("copy", list);
    return l;
}
