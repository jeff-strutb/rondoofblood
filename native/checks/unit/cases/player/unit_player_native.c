/*
 * unit_player_native.c: the native side of unit_player.c's units. Only the native headers are included here.
 *
 * The native pad read takes the card's pad byte from pad_held (system/pad.c, the engine's input): not linked in the harness, so
 * the adapter defines it, answering the byte the record side staged as BiosPadState (the first input of the read unit).
 */
#include <stdint.h>

#include "player/player_internal.h"
#include "system/pad.h"
#include "system/state.h"

static uint8_t card_pad;

uint8_t pad_held(unsigned pad)
{
    (void)pad;
    return card_pad;
}

uint8_t pad_pressed(unsigned pad)
{
    (void)pad;
    return 0;
}

void native_read_pad(const uint32_t *in, uint32_t *out)
{
    (void)out;
    card_pad = (uint8_t)in[0];
    player_read_pad();
}

void native_clear_pad_overrides(const uint32_t *in, uint32_t *out)
{
    (void)in;
    (void)out;
    player_clear_pad_overrides();
}

void native_face_by_pad(const uint32_t *in, uint32_t *out)
{
    (void)in;
    (void)out;
    player_face_by_pad();
}

void native_note_item_press(const uint32_t *in, uint32_t *out)
{
    (void)in;
    (void)out;
    player_note_item_press();
}
