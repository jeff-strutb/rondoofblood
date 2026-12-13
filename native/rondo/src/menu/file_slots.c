/*
 * file_slots.c: the file menu's events and its three save slots (the record's menu/file_select.c and file_menu.c).
 *
 * A slot is $30 bytes of the save file: a first byte of flags, four groups of five stage bits, the continues used, the
 * score total, the name. The menu shows how complete a slot is and which of 13 things it has done, copies it, erases it,
 * and copies what the stage code reads into its work area when a game starts.
 */
#include <string.h>

#include "data/data.h"
#include "data/file_menu_tables.h"
#include "menu/file_menu.h"
#include "menu/menu_internal.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/state.h"

#define EVENT_BYTES 32
#define BITS_PER_BYTE 8
#define PERCENT_PAIRS 5                 /* the stage byte pairs the percentage counts */
#define PERCENT_PER_FIRST_BIT 2
#define PERCENT_PER_PAIR_BIT 4
#define DISPLAYED_ITEMS 13

static uint8_t events[EVENT_BYTES];     /* the event flags (the record kept them at $26D3) */
STATE_KEEP(events);
/* A byte for each of the 13 things the slot has, then a zero (the record's $3D00 table): the map's neighbour tables name "no
   neighbour" as item 13 (gen/file_menu_data.c map_neighbours holds $0D), which reads that zero. */
static uint8_t cleared[DISPLAYED_ITEMS + 1];
STATE_KEEP(cleared);

/* The event's byte in the flags. The original's event number is a byte, so its byte index is under 32 (EVENT_BYTES); a number
   past 255 is a fault, and its byte is the first. */
static unsigned event_byte(const char *routine, unsigned event)
{
    return fault_index(routine, "event", event, EVENT_BYTES * BITS_PER_BYTE) >> 3;
}

/*
 * @routine 00DE:201 EventBitMask
 * @routine 00DE:1F9 EventBitTest
 * WHAT IT DOES: Whether one event is in the flags the save remembers: event n is bit (n AND 7) of byte (n / 8).
 */
bool menu_event_test(unsigned event)
{
    return (events[event_byte("EventBitTest", event)] & (1u << (event & 7))) != 0;
}

/* @routine 00DE:1EE EventBitSet: puts one event into the flags. */
void menu_event_set(unsigned event)
{
    events[event_byte("EventBitSet", event)] |= (uint8_t)(1u << (event & 7));
}

/* @routine 00DE:1E1 EventBitClear: takes one event out of the flags. */
void menu_event_clear(unsigned event)
{
    events[event_byte("EventBitClear", event)] &= (uint8_t)~(1u << (event & 7));
}

/* @routine 00DE:1D8 EventFlagsClear: forgets every event. */
void menu_events_clear(void)
{
    memset(events, 0, sizeof events);
}

unsigned menu_slot_index(unsigned slot)
{
    /* The original indexes its slot tables by the slot number (a slot's file bytes by the number times $30) with no wrap; a
       number past the file's three slots (or $FF, none) would read other bytes: it is a fault, and the slot is the first. */
    return fault_index("menu_slot_index", "slot", slot, MENU_SLOTS);
}

/* The chosen save slot's index (g.save_slot). Reading it with no slot chosen is a fault, as an index past the file's slots is,
   and gives the first slot. */
unsigned menu_chosen_slot(void)
{
    if (!g.save_slot.chosen) {
        fault("menu_chosen_slot", "slot (none chosen)", 0xFFu, MENU_SLOTS);
        return 0;
    }
    return menu_slot_index(g.save_slot.index);
}

SaveSlot *slot_data(unsigned slot)
{
    return &g.save_file.slots[menu_slot_index(slot)];
}

static unsigned set_bits(uint8_t byte)
{
    unsigned count = 0;

    for (unsigned i = 0; i < BITS_PER_BYTE; i++)
        count += (byte >> i) & 1u;
    return count;
}

/*
 * @routine 00DE:26D CountSetBits
 * @routine 00DE:216 SlotCompletionPercent
 * WHAT IT DOES: Works out how complete a save slot is, as a number for the file menu: two for each bit set in the
 * slot's first byte, and four for each bit set in the OR of its five pairs of bytes at offsets $0B and $10.
 * HOW: A plain sum (the original added in decimal mode; its digits are made where the menu draws them): at most
 * 8 * 2 + 5 * 4 * 8 = 176.
 */
unsigned slot_completion(unsigned slot)
{
    const SaveSlot *s = slot_data(slot);
    unsigned percent = PERCENT_PER_FIRST_BIT * set_bits(s->character_bits);

    for (unsigned i = 0; i < PERCENT_PAIRS; i++)
        percent += PERCENT_PER_PAIR_BIT * set_bits((uint8_t)(s->visited[i] | s->visited[SAVE_STAGE_GROUP_BYTES + i]));
    return percent;
}

/*
 * @routine 00DE:7B1 SlotClearedFlags
 * @routine 00DE:7A3 SlotLastClearedFlag
 * WHAT IT DOES: For the chosen save slot (g.save_slot), marks which of 13 things it has: set when the slot has any of the
 * bits a table names for the thing, in the OR of its two stage bytes at +$01 and +$06 over the table's offset; then finds
 * the highest thing marked, or 0 if there is none.
 */
unsigned slot_last_cleared(void)
{
    const SaveSlot *s = slot_data(menu_chosen_slot());
    unsigned found = 0;

    for (unsigned item = 0; item < DISPLAYED_ITEMS; item++) {
        unsigned at = file_menu_cleared_offset(item);
        uint8_t has = (uint8_t)((s->reached[at] | s->reached[SAVE_STAGE_GROUP_BYTES + at]) & file_menu_cleared_mask(item));

        cleared[item] = has != 0;
        if (has != 0)
            found = item;
    }
    cleared[DISPLAYED_ITEMS] = 0;       /* the table's zero: "no neighbour" */
    return found;
}

/*
 * @routine 00DD:699 SlotToWorkArea
 * WHAT IT DOES: Copies the chosen save slot's bytes the stage code reads into their work area: the character, the two
 * continues bytes, the stage bits reached (two groups of five) and visited (two groups of five).
 */
void slot_to_work_area(void)
{
    const SaveSlot *s = slot_data(menu_chosen_slot());

    g.progress_character = s->character_bits;
    g.continues = s->continues;
    for (unsigned i = 0; i < SAVE_STAGE_BYTES; i++) {
        g.stages_reached[i] = s->reached[i];
        g.stages_visited[i] = s->visited[i];
    }
}

/*
 * @routine 00C3:37F FileMenuEraseWait
 * WHAT IT DOES (the erase): the slot's progress and character go to zero and its $30 bytes of the file are cleared.
 */
void slot_erase(unsigned slot)
{
    g.menu_slot_progress[menu_slot_index(slot)] = 0;
    g.menu_slot_character[menu_slot_index(slot)] = 0;
    memset(slot_data(slot), 0, sizeof(SaveSlot));
}

/*
 * @routine 00C3:469 FileMenuCopyMake
 * WHAT IT DOES (the copy): the slot copied from is copied to the slot copied to: its $30 bytes of the file, its progress, its
 * character and its mark.
 */
void slot_copy(unsigned from, unsigned to)
{
    *slot_data(to) = *slot_data(from);
    g.menu_slot_progress[menu_slot_index(to)] = g.menu_slot_progress[menu_slot_index(from)];
    g.menu_slot_character[menu_slot_index(to)] = g.menu_slot_character[menu_slot_index(from)];
    g.menu_slot_music[menu_slot_index(to)] = g.menu_slot_music[menu_slot_index(from)];
}

/*
 * @routine 00DE:7B1 SlotClearedFlags
 * WHAT IT DOES: Whether item `item` (0 to DISPLAYED_ITEMS; item 13 is the table's zero) of the flags the last slot_last_cleared
 * found is set (the record's bytes at $3D00).
 */
bool menu_slot_cleared(unsigned item)
{
    /* The map's neighbour tables hold items 0 to 13 (gen/file_menu_data.c map_neighbours, largest $0D) and the cursor
       and mark items are the 13 marks; an item past 13 would read the bytes after the table. */
    return cleared[fault_index("SlotClearedFlags", "item", item, DISPLAYED_ITEMS + 1)] != 0;
}
