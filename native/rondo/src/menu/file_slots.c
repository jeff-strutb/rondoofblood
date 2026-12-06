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
#include "system/dev_state.h"
#include "system/state.h"

#define EVENT_BYTES 32
#define BITS_PER_BYTE 8
#define PERCENT_PAIRS 5                 /* the stage byte pairs the percentage counts */
#define PERCENT_PER_FIRST_BIT 2
#define PERCENT_PER_PAIR_BIT 4
#define DECIMAL_BASE 10
#define DISPLAYED_ITEMS 13

static uint8_t events[EVENT_BYTES];     /* the event flags (the record kept them at $26D3) */
STATE_KEEP(events);
static uint8_t cleared[DISPLAYED_ITEMS + 1];  /* a byte for each of the 13 things the slot has, then a zero (at $3D00) */
STATE_KEEP(cleared);

/*
 * @routine 00DE:201 EventBitMask
 * @routine 00DE:1F9 EventBitTest
 * WHAT IT DOES: Whether one event is in the flags the save remembers: event n is bit (n AND 7) of byte (n / 8).
 */
bool menu_event_test(unsigned event)
{
    return (events[(event >> 3) % EVENT_BYTES] & (1u << (event & 7))) != 0;
}

/* @routine 00DE:1EE EventBitSet: puts one event into the flags. */
void menu_event_set(unsigned event)
{
    events[(event >> 3) % EVENT_BYTES] |= (uint8_t)(1u << (event & 7));
}

/* @routine 00DE:1E1 EventBitClear: takes one event out of the flags. */
void menu_event_clear(unsigned event)
{
    events[(event >> 3) % EVENT_BYTES] &= (uint8_t)~(1u << (event & 7));
}

/* @routine 00DE:1D8 EventFlagsClear: forgets every event. */
void menu_events_clear(void)
{
    memset(events, 0, sizeof events);
}

SaveSlot *slot_data(unsigned slot)
{
    return &g.save_file.slots[slot % MENU_SLOTS];       /* a slot lies save_slot_offset (index times $30) bytes into the disk file */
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
 * WHAT IT DOES: Works out how complete a save slot is, as a decimal number for the file menu: two for each bit set in the
 * slot's first byte, and four for each bit set in the OR of its five pairs of bytes at offsets $0B and $10.
 * HOW: The sum is built in decimal (the original added in decimal mode): at most 8 * 2 + 5 * 4 * 8 = 176, so three digits.
 */
unsigned slot_completion_bcd(unsigned slot)
{
    const SaveSlot *s = slot_data(slot);
    unsigned percent = PERCENT_PER_FIRST_BIT * set_bits(s->character_bits);

    for (unsigned i = 0; i < PERCENT_PAIRS; i++)
        percent += PERCENT_PER_PAIR_BIT * set_bits((uint8_t)(s->visited[i] | s->visited[SLOT_GROUP_BYTES + i]));
    return ((percent / (DECIMAL_BASE * DECIMAL_BASE)) << 8) | (((percent / DECIMAL_BASE) % DECIMAL_BASE) << 4) |
           (percent % DECIMAL_BASE);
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
    const SaveSlot *s = slot_data(g.save_slot);
    unsigned found = 0;

    for (unsigned item = 0; item < DISPLAYED_ITEMS; item++) {
        unsigned at = file_menu_cleared_offset(item);
        uint8_t has = (uint8_t)((s->reached[at] | s->reached[SLOT_GROUP_BYTES + at]) & file_menu_cleared_mask(item));

        cleared[item] = has != 0;
        if (has != 0)
            found = item;
    }
    cleared[DISPLAYED_ITEMS] = 0;
    return found;
}

/*
 * @routine 00DD:699 SlotToWorkArea
 * WHAT IT DOES: Copies the chosen save slot's bytes the stage code reads into their work area: the character, the two
 * continues bytes, the stage bits reached (two groups of five) and visited (two groups of five).
 */
void slot_to_work_area(void)
{
    const SaveSlot *s = slot_data(g.save_slot);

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
    g.menu_slot_progress[slot % MENU_SLOTS] = 0;
    g.menu_slot_character[slot % MENU_SLOTS] = 0;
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
    g.menu_slot_progress[to % MENU_SLOTS] = g.menu_slot_progress[from % MENU_SLOTS];
    g.menu_slot_character[to % MENU_SLOTS] = g.menu_slot_character[from % MENU_SLOTS];
    g.menu_slot_music[to % MENU_SLOTS] = g.menu_slot_music[from % MENU_SLOTS];
}

/*
 * @routine 00DE:7B1 SlotClearedFlags
 * WHAT IT DOES: Whether item `item` (< CLEARED_ITEMS) of the flags the last slot_last_cleared found is set (the record's bytes
 * at $3D00).
 */
bool menu_slot_cleared(unsigned item)
{
    return item < DISPLAYED_ITEMS && cleared[item] != 0;
}
