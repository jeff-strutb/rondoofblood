/*
 * player_items.c: what the item button does for Richter: the item crash, the use of the item in hand (the whip, a thrown
 * item, items 6, 7 and 8), and the latch that keeps a press until a state acts on it.
 *
 * The item in hand is ITEM_IN_HAND (0 and 1 the whip, 2 to 5 thrown, 6 to 8 special). An item in flight is an object in one
 * of slots 5 to 15; up to three thrown items fly at once, in slots 5, 8 and 11. g.attack_kind is what the attack that follows
 * a use is: 0 the whip, else the item's attack.
 */
#include <stdbool.h>
#include <stdint.h>

#include "player/player_air.h"
#include "player/player_internal.h"
#include "system/channels.h"

enum {
    FIRST_ITEM_SLOT = 3,                /* the crash clears slots 3 (the whip) to 15 */
    ITEM_SLOT_END = 16,
    FIRST_FLIGHT_SLOT = 5,              /* items in flight: slots 5 to 15 */
    SLOT_A = 5, SLOT_B = 8, SLOT_C = 11,
    ITEM_CHANNEL = 6,                   /* the sound list channel and the script slot of an item's start */
    ITEM_SCRIPT_SLOT = 6,
    LIST_KIND = 2, SCRIPT_KIND = 1,
    ITEM_THROWN_FIRST = 2, ITEM_THROWN_LAST = 5, ITEM_SIX = 6, ITEM_SEVEN = 7, ITEM_EIGHT = 8,
    ITEM_SIX_LIST = 0x54, ITEM_SIX_SCRIPT = 7,
    ITEM_EIGHT_LIST = 0x53, ITEM_EIGHT_SCRIPT = 0x15
};

/*
 * @routine 01BB:7FC RichterTryItemCrash
 * WHAT IT DOES: The item crash: on a press of the item button with no item of his out (slots 3 to 15 empty), clears those
 * slots and, if he has the hearts the crash costs, starts its sound and its script and pays the hearts. Says whether it
 * started; when it does not, the forced press is dropped.
 * WAITS: no.
 */
bool player_try_item_crash(void)
{
    uint8_t slot, item, cost, list, script;

    if (g.pad_pressed & PAD_SELECT_PLAYER) {
        for (slot = FIRST_ITEM_SLOT; slot < ITEM_SLOT_END; slot++) {
            if (g.objects[slot].kind != 0) {
                g.forced_press = 0;
                return false;
            }
        }
        for (slot = ITEM_SLOT_END - 1; slot >= FIRST_ITEM_SLOT; slot--)
            object_clear(slot);
        item = ITEM_IN_HAND;
        cost = player_table8(PT_ITEM_COSTS, item);
        if (HEARTS >= cost) {
            list = player_table8(PT_ITEM_CRASH_LISTS, item);
            if (list != 0)
                list_channel_start(ITEM_CHANNEL, LIST_KIND, list);
            g.item_first_use = 0;
            script = player_table8(PT_ITEM_CRASH_SCRIPTS, item);
            if (script != 0)
                script_slot_start(ITEM_SCRIPT_SLOT, SCRIPT_KIND, script);
            HEARTS = player_hearts_subtract(HEARTS, cost);
            return true;
        }
    }
    g.forced_press = 0;
    return false;
}

/*
 * @routine 01BC:1DF RichterFindItemOut
 * WHAT IT DOES: Says whether any of slots 5 to 15 holds an object: an item of his is out.
 * WAITS: no.
 */
bool player_find_item_out(void)
{
    uint8_t slot;

    for (slot = FIRST_FLIGHT_SLOT; slot < ITEM_SLOT_END; slot++) {
        if (g.objects[slot].kind != 0)
            return true;
    }
    return false;
}

/* He attacks with the whip: the item was not used. */
static void use_whip(void)
{
    g.attack_kind = 0;
}

/* The item is used: its attack, and its hearts paid. */
static void use_item_pay(void)
{
    uint8_t item = ITEM_IN_HAND;

    g.attack_kind = player_table8(PT_ITEM_ATTACKS, item);
    HEARTS = player_hearts_subtract(HEARTS, player_table8(PT_ITEM_USE_COSTS, item));
}

/*
 * @routine 01BC:15B RichterUseThrownItem
 * WHAT IT DOES: Items 2 to 5, which can be thrown up to three at a time: the first throw of a use starts the item's sound and
 * script, unless an item is out already; a second or third throw needs more hearts, and a fourth is refused (the whip).
 * Then the item's attack, and its hearts paid.
 * WAITS: no.
 */
static void use_thrown_item(void)
{
    uint8_t item = ITEM_IN_HAND;

    if (g.item_first_use != 0) {
        if (player_find_item_out()) {
            use_whip();
            return;
        }
        list_channel_start(ITEM_CHANNEL, LIST_KIND, player_table8(PT_ITEM_USE_LISTS, item));
        g.item_first_use = 0;
        script_slot_start(ITEM_SCRIPT_SLOT, SCRIPT_KIND, player_table8(PT_ITEM_USE_SCRIPTS, item));
    }
    if (g.objects[SLOT_A].kind != 0) {
        if (HEARTS < player_table8(PT_ITEM_SECOND_COSTS, item)) {
            use_whip();
            return;
        }
        if (g.objects[SLOT_B].kind != 0) {
            if (HEARTS < player_table8(PT_ITEM_THIRD_COSTS, item)) {
                use_whip();
                return;
            }
            if (g.objects[SLOT_C].kind != 0) {
                use_whip();
                return;
            }
        }
    }
    use_item_pay();
}

/* The start item 6 and item 8 share: with no item out, the first use starts a sound list and a script. */
static void use_single_item(uint8_t list, uint8_t script)
{
    if (player_find_item_out()) {
        use_whip();
        return;
    }
    if (g.item_first_use != 0) {
        list_channel_start(ITEM_CHANNEL, LIST_KIND, list);
        script_slot_start(ITEM_SCRIPT_SLOT, SCRIPT_KIND, script);
        g.item_first_use = 0;
    }
    use_item_pay();
}

/*
 * @routine 01BC:1B1 RichterUseItemSix
 * WHAT IT DOES: Item 6: only with no item out; the first use starts sound list $54 and script 7. Then the item's attack, and
 * its hearts paid.
 * WAITS: no.
 */
static void use_item_six(void)
{
    use_single_item(ITEM_SIX_LIST, ITEM_SIX_SCRIPT);
}

/*
 * @routine 01BC:1CD RichterUseItemSeven
 * WHAT IT DOES: Item 7: used while one of slots 5, 8 and 11 is free; then the item's attack, and its hearts paid. With all
 * three taken, the whip.
 * WAITS: no.
 */
static void use_item_seven(void)
{
    if (g.objects[SLOT_A].kind == 0 || g.objects[SLOT_B].kind == 0 || g.objects[SLOT_C].kind == 0)
        use_item_pay();
    else
        use_whip();
}

/*
 * @routine 01BC:1EC RichterUseItemEight
 * WHAT IT DOES: Item 8: only with no item out; the first use starts sound list $53 and script $15. Then the item's attack,
 * and its hearts paid.
 * WAITS: no.
 */
static void use_item_eight(void)
{
    use_single_item(ITEM_EIGHT_LIST, ITEM_EIGHT_SCRIPT);
}

/*
 * @routine 01BC:134 RichterUseItemPaid
 * WHAT IT DOES: The use of the item in hand from the hearts on: with the hearts the item costs, the item's own way of being
 * used (thrown, or items 6, 7 and 8); too few hearts, or an item that is the whip (0 and 1, and anything past 8), and he
 * attacks with the whip. In every case he attacks: g.attack_kind says with what.
 * WAITS: no.
 */
void player_use_item_paid(void)
{
    uint8_t item = ITEM_IN_HAND;

    if (HEARTS < player_table8(PT_ITEM_USE_COSTS, item)) {
        use_whip();
        return;
    }
    if (item >= ITEM_THROWN_FIRST && item <= ITEM_THROWN_LAST)
        use_thrown_item();
    else if (item == ITEM_SIX)
        use_item_six();
    else if (item == ITEM_SEVEN)
        use_item_seven();
    else if (item == ITEM_EIGHT)
        use_item_eight();
    else
        use_whip();
}

/*
 * @routine 01BC:129 RichterUseItem
 * WHAT IT DOES: The attack button: on its new press he attacks. With the use direction held and the hearts the item costs the
 * attack is the item's; otherwise the whip (g.attack_kind 0). True when he attacks.
 * WAITS: no.
 */
bool player_use_item(void)
{
    if (!(g.pad_pressed & PAD_ATTACK_BIT))
        return false;
    if (!(g.pad_held & PAD_DOWN_HELD))
        use_whip();
    else
        player_use_item_paid();
    return true;
}

/*
 * @routine 01BC:11A RichterUseItemOrUpPress
 * WHAT IT DOES: The use as player_use_item makes it; or, with no new press of the attack button, the attack button held
 * and the use direction newly pressed use the item all the same. True when he attacks.
 * WAITS: no.
 */
bool player_use_item_or_up_press(void)
{
    if (player_use_item())
        return true;
    if (!(g.pad_held & PAD_ATTACK_BIT))
        return false;
    if (!(g.pad_pressed & PAD_DOWN_HELD))
        return false;
    player_use_item_paid();
    return true;
}

/*
 * @routine 01BC:113 RichterLatchBits
 * WHAT IT DOES: Adds the buttons to the ones latched in g.forced_press_b.
 * WAITS: no.
 */
void player_latch_bits(uint8_t buttons)
{
    g.forced_press_b |= buttons;
}

/*
 * @routine 01BB:909 RichterLatchButtons
 * WHAT IT DOES: Keeps the attack and jump presses until a state acts on them.
 * WAITS: no.
 */
void player_latch_buttons(void)
{
    player_latch_bits(g.pad_pressed & PAD_ATTACK_BIT);
    player_latch_bits(g.pad_pressed & PAD_JUMP_BIT);
}
