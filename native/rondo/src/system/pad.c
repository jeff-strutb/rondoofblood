/*
 * pad.c: ex_joysns's work (System Card guide 4.5): the pads from the engine's input, and the new presses.
 * Controls: a controller's east and south buttons are I and II, back is select, menu is run; the keyboard's X, Z, Shift
 * and Return are I, II, select and run, its arrow keys the directions (first pad only).
 */
#include <stdio.h>
#include <stdlib.h>

#include "system/dev_state.h"
#include "system/fault.h"
#include "system/pad.h"
#include "system/state.h"

#define KEY_X 0x58
#define KEY_Z 0x5A
#define KEY_SHIFT 0x10
#define KEY_RETURN 0x0D
#define KEY_LEFT 0x25
#define KEY_UP 0x26
#define KEY_RIGHT 0x27
#define KEY_DOWN 0x28

static uint8_t now[PADS];
STATE_KEEP(now);
static uint8_t pressed[PADS];
STATE_KEEP(pressed);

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

/*
 * The lockstep pad (a development aid, off unless RONDO_DEV_PADMAP=FILE): the first pad as the original's logic read it, by the
 * state the logic began from: lines "RANDOM TICK PAD" (hex), the 32-bit random state and frame tick, then the pad. A frame whose
 * state is not in the file reads the engine's input as usual. tools/rondo/lockstep writes the file from the original's record.
 */
#define PADMAP_SLOTS 65536u

typedef struct { uint32_t key; uint8_t tick, pad, used; } PadMapEntry;

static PadMapEntry *padmap;


static unsigned padmap_slot(uint32_t key, uint8_t tick) { return (unsigned)((key * 2654435761u) ^ tick) & (PADMAP_SLOTS - 1u); }

static void padmap_load(void)
{
    static int loaded;
    const char *path = getenv("RONDO_DEV_PADMAP");
    FILE *f;
    unsigned key, tick, pad;

    if (loaded)
        return;
    loaded = 1;
    if (!path || !(f = fopen(path, "r")))
        return;
    padmap = calloc(PADMAP_SLOTS, sizeof *padmap);
    while (padmap && fscanf(f, "%x %x %x", &key, &tick, &pad) == 3) {
        unsigned i = padmap_slot(key, (uint8_t)tick);

        while (padmap[i].used && !(padmap[i].key == key && padmap[i].tick == tick))
            i = (i + 1u) & (PADMAP_SLOTS - 1u);
        padmap[i] = (PadMapEntry){ key, (uint8_t)tick, (uint8_t)pad, 1 };
    }
    fclose(f);
}

static bool padmap_find(uint8_t *pad)
{
    uint32_t key;
    unsigned i;

    padmap_load();
    if (!padmap)
        return false;
    key = g.random;
    for (i = padmap_slot(key, g.frame_tick); padmap[i].used; i = (i + 1u) & (PADMAP_SLOTS - 1u))
        if (padmap[i].key == key && padmap[i].tick == g.frame_tick) {
            *pad = padmap[i].pad;
            return true;
        }
    return false;
}

void pad_read(const npce_input *input)
{
    for (unsigned c = 0; c < PADS; c++) {
        uint8_t held = pad_of(input, c);

        if (c == 0)
            (void)padmap_find(&held);

        pressed[c] = (uint8_t)(held & ~now[c]);
        now[c] = held;
    }
}

/* A pad number past PADS is a fault: every caller passes 0 or a constant below PADS, and a wrong number must not read or write
   another pad, so it reads as no buttons and writes nothing. */
uint8_t pad_held(unsigned pad)
{
    if (pad >= PADS) {
        fault("pad_held", "pad", pad, PADS);
        return 0;
    }
    return now[pad];
}

uint8_t pad_pressed(unsigned pad)
{
    if (pad >= PADS) {
        fault("pad_pressed", "pad", pad, PADS);
        return 0;
    }
    return pressed[pad];
}

/* A demo's record gives the pad for this frame in place of what the player's buttons read. */
void pad_override(unsigned pad, uint8_t held, uint8_t newly)
{
    if (pad >= PADS) {
        fault("pad_override", "pad", pad, PADS);
        return;
    }
    now[pad] = held;
    pressed[pad] = newly;
}

bool pad_soft_reset(void)
{
    return pressed[0] == PAD_SELECT && now[0] == (PAD_SELECT | PAD_RUN);
}
