/*
 * pad.c: ex_joysns's work (System Card guide 4.5): the pads from the engine's input, and the new presses.
 * Controls: a controller's east and south buttons are I and II, back is select, menu is run; the keyboard's X, Z, Shift
 * and Return are I, II, select and run, its arrow keys the directions (first pad only).
 */
#include "system/pad.h"

#define KEY_X 0x58
#define KEY_Z 0x5A
#define KEY_SHIFT 0x10
#define KEY_RETURN 0x0D
#define KEY_LEFT 0x25
#define KEY_UP 0x26
#define KEY_RIGHT 0x27
#define KEY_DOWN 0x28

static uint8_t now[PADS];
static uint8_t pressed[PADS];

static uint8_t pad_of(const npce_input *in, unsigned c)
{
    uint16_t b = in->controller[c].on ? in->controller[c].buttons : 0;
    uint8_t p = 0;

    if (b & NPCE_CTL_EAST) p |= PAD_I;
    if (b & NPCE_CTL_SOUTH) p |= PAD_II;
    if (b & NPCE_CTL_BACK) p |= PAD_SELECT;
    if (b & NPCE_CTL_MENU) p |= PAD_RUN;
    if (b & NPCE_CTL_UP) p |= PAD_UP;
    if (b & NPCE_CTL_RIGHT) p |= PAD_RIGHT;
    if (b & NPCE_CTL_DOWN) p |= PAD_DOWN;
    if (b & NPCE_CTL_LEFT) p |= PAD_LEFT;
    if (c == 0) {
        if (NPCE_KEY_HELD(in, KEY_X)) p |= PAD_I;
        if (NPCE_KEY_HELD(in, KEY_Z)) p |= PAD_II;
        if (NPCE_KEY_HELD(in, KEY_SHIFT)) p |= PAD_SELECT;
        if (NPCE_KEY_HELD(in, KEY_RETURN)) p |= PAD_RUN;
        if (NPCE_KEY_HELD(in, KEY_UP)) p |= PAD_UP;
        if (NPCE_KEY_HELD(in, KEY_RIGHT)) p |= PAD_RIGHT;
        if (NPCE_KEY_HELD(in, KEY_DOWN)) p |= PAD_DOWN;
        if (NPCE_KEY_HELD(in, KEY_LEFT)) p |= PAD_LEFT;
    }
    return p;
}

void pad_read(const npce_input *input)
{
    for (unsigned c = 0; c < PADS; c++) {
        uint8_t held = pad_of(input, c);

        pressed[c] = (uint8_t)(held & ~now[c]);
        now[c] = held;
    }
}

uint8_t pad_held(unsigned pad)
{
    return now[pad % PADS];
}

uint8_t pad_pressed(unsigned pad)
{
    return pressed[pad % PADS];
}

bool pad_soft_reset(void)
{
    return pressed[0] == PAD_SELECT && now[0] == (PAD_SELECT | PAD_RUN);
}

/*
 * WHAT IT DOES: Replaces what ex_joysns read this frame for pad `pad`: the buttons held and the buttons newly pressed (a demo's
 * record plays the pad back this way). The next frame's read starts from what was set here.
 */
void pad_override(unsigned pad, uint8_t held, uint8_t newly)
{
    now[pad % PADS] = held;
    pressed[pad % PADS] = newly;
}
