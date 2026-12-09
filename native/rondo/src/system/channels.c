/*
 * channels.c: the starts of the list channels and script slots (src/rondo/system/channels.c). The record's
 * zero-slot entries are the same code as the others with the slot 0, so each pair is one function (decision 7).
 */
#include <string.h>

#include "system/channels.h"
#include "system/fault.h"
#include "system/state.h"

#define SCRIPT_SLOT_BUSY_CHECK 3        /* StartSoleScriptSlot's slot that must be empty */
#define KIND_SOLE_SCRIPT 5

/* A channel or slot number past its array is a fault, and the call writes nothing: the arrays are LIST_CHANNELS and SCRIPT_SLOTS
   entries (state.h), and the original's columns have no such guard, so a wrong number must not write past the arrays. */

void list_channels_clear(void)
{
    memset(g.list_channels, 0, sizeof g.list_channels);
}

void list_channel_start(uint8_t channel, ListChannelKind kind, uint8_t list)
{
    if (channel >= LIST_CHANNELS) {
        fault("list_channel_start", "channel", channel, LIST_CHANNELS);
        return;
    }
    g.list_channels[channel].list = list;
    g.list_channels[channel].kind = kind;
    g.list_channels[channel].place = 0;
    g.list_channels[channel].hold = 0;
}

void script_slot_clear(uint8_t slot)
{
    if (slot >= SCRIPT_SLOTS) {
        fault("script_slot_clear", "slot", slot, SCRIPT_SLOTS);
        return;
    }
    memset(&g.script_slots[slot], 0, sizeof g.script_slots[slot]);
}

void script_slot_set(uint8_t slot, uint8_t kind, uint8_t script)
{
    if (slot >= SCRIPT_SLOTS) {
        fault("script_slot_set", "slot", slot, SCRIPT_SLOTS);
        return;
    }
    g.script_slots[slot].kind = kind;
    g.script_slots[slot].script = script;
}

void script_slot_start(uint8_t slot, uint8_t kind, uint8_t script)
{
    script_slot_clear(slot);
    script_slot_set(slot, kind, script);
}

bool script_slot_start_sole(uint8_t slot, uint8_t script)
{
    if (g.script_slots[SCRIPT_SLOT_BUSY_CHECK].kind != 0)
        return false;
    script_slot_start(slot, KIND_SOLE_SCRIPT, script);
    return true;
}
