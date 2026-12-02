/*
 * unit_player.c: the units of Richter's pad routines (native/rondo/src/player/player_input.c) against the record's
 * src/rondo/object/player_input.c. Record side only: the native adapters are in unit_player_native.c (the two state headers
 * cannot be included together).
 *
 * Each unit stages the memory the routine reads and writes with values of its own in every byte it should change, so a routine
 * that forgets one is caught; compare_state compares every field of g either side wrote. Registers other than a result's are
 * not compared. The routines that read an animation or an item table (the overlay's bytes) are not here: NOT_RUN.md.
 *
 * To wire in (the harness's, not this session's): `player_units` and `player_unit_count` into harness.h and run.c next to
 * menu_units (HAVE_PLAYER), and this file, unit_player_native.c and native/rondo/src/player/player_input.c into build.py's group
 * lists; the native adapter defines pad_held (the engine's pad is not linked): it answers the staged pad byte.
 */
#include "access.h"
#include "harness.h"

void native_read_pad(const uint32_t *in, uint32_t *out);
void native_clear_pad_overrides(const uint32_t *in, uint32_t *out);
void native_face_by_pad(const uint32_t *in, uint32_t *out);
void native_note_item_press(const uint32_t *in, uint32_t *out);

void abi_RichterReadPad(void);
void abi_RichterClearPadOverrides(void);
void abi_RichterFaceByPad(void);
void abi_RichterNoteItemPress(void);

/* in: the pad the card read (BiosPadState), the pad held and the four frames of history before it, the junk for the rest */
static void stage_read_pad(const uint32_t *in)
{
    wr8(BiosPadState, (uint8_t)in[0]);
    WR8(ZP->pad_held, (uint8_t)in[1]);
    wr8(PadHistory, (uint8_t)in[2]);
    wr8(PadHistory + 1, (uint8_t)(in[2] >> 8));
    wr8(PadHistory + 2, (uint8_t)(in[2] >> 16));
    wr8(PadHistory + 3, (uint8_t)(in[2] >> 24));
    WR8(ZP->pad_previous, (uint8_t)(in[3]));
    WR8(ZP->pad_pressed, (uint8_t)(in[3] >> 4));
}

static const Unit read_pad_unit = {
    "RichterReadPad", "RichterReadPad (01BB:611)", "player_read_pad", 4,
    { { "card_pad", 0xFF }, { "held", 0xFF }, { "history", 0xFFFFFFFFu }, { "junk", 0xFF } },
    0, { 0 }, 1, 0, stage_read_pad, abi_RichterReadPad, 0, native_read_pad
};

static void stage_clear_overrides(const uint32_t *in)
{
    for (unsigned i = 0; i < 4; i++)
        wr8((uint16_t)(PadOverrides + i), (uint8_t)(in[0] + i + 1));
}

static const Unit clear_overrides_unit = {
    "RichterClearPadOverrides", "RichterClearPadOverrides (01BB:64C)", "player_clear_pad_overrides", 1,
    { { "junk", 0xFF } }, 0, { 0 }, 1, 0, stage_clear_overrides, abi_RichterClearPadOverrides, 0,
    native_clear_pad_overrides
};

/* in: the pad held, the facing before */
static void stage_face(const uint32_t *in)
{
    WR8(ZP->pad_held, (uint8_t)in[0]);
    WR8(OBJ->facing_left[0], (uint8_t)in[1]);
}

static const Unit face_unit = {
    "RichterFaceByPad", "RichterFaceByPad (01BB:7CA)", "player_face_by_pad", 2,
    { { "held", 0xFF }, { "facing", 1 } }, 0, { 0 }, 1, 0, stage_face, abi_RichterFaceByPad, 0, native_face_by_pad
};

/* in: the pad newly pressed, the forced press before */
static void stage_note_item(const uint32_t *in)
{
    WR8(ZP->pad_pressed, (uint8_t)in[0]);
    wr8(PadForcedPress, (uint8_t)in[1]);
}

static const Unit note_item_unit = {
    "RichterNoteItemPress", "RichterNoteItemPress (01BB:7DD)", "player_note_item_press", 2,
    { { "pressed", 0xFF }, { "forced", 0xFF } }, 0, { 0 }, 1, 0, stage_note_item, abi_RichterNoteItemPress, 0,
    native_note_item_press
};

const Unit *const player_units[] = { &read_pad_unit, &clear_overrides_unit, &face_unit, &note_item_unit };
const unsigned player_unit_count = sizeof player_units / sizeof player_units[0];
