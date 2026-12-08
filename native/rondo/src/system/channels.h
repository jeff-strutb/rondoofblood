/*
 * channels.h: starting the scene's and the stage's per-frame channels (src/rondo/system/channels.c): 8 list channels
 * (a kind, a list of VRAM lists or copies to play, a place in it and a hold timer) and 12 script slots (a kind, a script
 * and six fields the scripts keep). The code that runs them each frame is the overlay's (menu/, the stage).
 */
#ifndef RONDO_CHANNELS_H
#define RONDO_CHANNELS_H

#include <stdbool.h>
#include <stdint.h>

/* What a list channel does with its list (RunListChannel by its kind): 1 plays a list of VRAM lists with a hold between them, 3 steps
   a list of VRAM copies, any other (the game starts 2) runs one VRAM list and frees the channel. */
typedef enum ListChannelKind {
    LIST_KIND_PLAY = 1,
    LIST_KIND_ONCE = 2,
    LIST_KIND_COPIES = 3
} ListChannelKind;

/* @routine 0045:506 ClearListChannels: every list channel stopped. */
void list_channels_clear(void);
/*
 * @routine 0045:50E StartListChannel0Kind1
 * @routine 0045:50F StartListChannelKind1
 * @routine 0045:51E StartListChannel0Kind2
 * @routine 0045:51F StartListChannelKind2
 * @routine 0045:526 StartListChannelKind3
 * Starts list channel `channel` (0 for the "0" entries) as `kind` (1, 2 or 3) playing list `list`, at its start.
 */
void list_channel_start(uint8_t channel, ListChannelKind kind, uint8_t list);
/* Where the object that starts the channel's list stands in the world (world pixels): the list's map pieces are drawn at the ring places its
   data names, and the terrain they carry goes to the world cells of those places at that object. Set before the start. */
void list_channel_anchor(uint8_t channel, int x, int y);
/* @routine 0045:56E ClearScriptSlot: a script slot emptied. */
void script_slot_clear(uint8_t slot);
/*
 * @routine 0045:52D StartScriptSlot0Kind1
 * @routine 0045:52E StartScriptSlotKind1
 * @routine 0045:53B StartScriptSlot0Kind2
 * @routine 0045:53C StartScriptSlotKind2
 * @routine 0045:543 StartScriptSlot0Kind3
 * @routine 0045:544 StartScriptSlotKind3
 * @routine 0045:54B StartScriptSlotKind4
 * @routine 0045:562 StartScriptSlotKind6
 * @routine 0045:568 StartScriptSlotKind7
 * @routine 00E0:3DF StartScriptSlotKind6B (the file menu's near copy)
 * @routine 00E0:3E5 StartScriptSlotKind7B (the file menu's near copy)
 * Starts script slot `slot` (0 for the "0" entries) emptied, as `kind` running `script`.
 */
void script_slot_start(uint8_t slot, uint8_t kind, uint8_t script);
/* @routine 0045:533 SetScriptSlotKindAndScript: the kind and script of a slot stored, the rest as it is. */
void script_slot_set(uint8_t slot, uint8_t kind, uint8_t script);
/* @routine 0045:552 StartSoleScriptSlot: starts the slot as kind 5 unless slot 3 is in use; true when started. */
bool script_slot_start_sole(uint8_t slot, uint8_t script);

#endif
