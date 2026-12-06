/*
 * maria_input.c: Maria's pad and animation helpers and her item routines, from her overlay: what the pad holds and what was newly
 * pressed, her pad sequence, stepping through an animation's frames, the item crash and the use of the item in hand.
 *
 * Most of it is the twin of Richter's player_input.c and player_items.c with her tables and her numbers (her item slots are 3 to
 * 14, her item use is her own code); the pad read, the pad sequence and the use of the item are hers alone. Her animation lists
 * and her tables are read through data/maria_input_tables.h.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/maria_input_tables.h"
#include "player/maria_input.h"
#include "player/player_internal.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/pad.h"

enum {
    ANIMATION_STOPPED = 0xFF,           /* the timer of an animation that has stopped, and the list's end mark */
    ANIMATION_LOOPS = 0xFE,             /* the list's mark to start over */
    ITEM_READY_VALUE = 0x0F,
    ITEM_REQUEST = 0x04,
    FIRST_ITEM_SLOT = 3,                /* the crash clears slots 3 to 14 */
    ITEM_SLOT_END = 15,
    FIRST_LIVE_SLOT = 5,                /* an item of hers alive: slots 5 to 14 */
    ITEM_CHANNEL = 6,                   /* the sound list channel and the script slot of an item's start */
    ITEM_SCRIPT_SLOT = 6,
    LIST_KIND = 2, SCRIPT_KIND = 1,
    ITEM_THROWN_FIRST = 2,              /* the items from this one are thrown */
    SLOT_A = 5, SLOT_B = 8,
    KIND_IGNORED = 0x18,                /* an object of this kind is not an item of hers in flight */
    ATTACK_BY_THROW = 1,                /* g.attack_kind for a thrown item */
    ATTACK_ALL = 0xFF,                  /* g.attack_kind with her pad sequence done */
    ITEM_DELAY = 0x10,                  /* frames before her attack button counts again */
    SEQUENCE_STEPS = 3,
    SEQUENCE_TIME = 10,                 /* frames each direction of the sequence has after the last */
    PAD_DIRECTION_BITS = 0xF0,
    SEQUENCE_STATES = 5                 /* her pad sequence counts in the states below this one */
};

/* Her pad sequence's three bytes, which her overlay keeps after the hold's count ($3BE5 to $3BE7; no row in the shared state yet). */
static uint8_t sequence_step;
STATE_KEEP(sequence_step);
static uint8_t sequence_timer;
STATE_KEEP(sequence_timer);
static uint8_t sequence_done;
STATE_KEEP(sequence_done);

/*
 * @routine 01E0:124 MariaReadPad
 * WHAT IT DOES: Reads the pad for the frame: what is held, and what is newly pressed (the bits that are set now and were not the
 * frame before). Unlike Richter's it does not steady bit 0 and keeps no history of the last frames.
 * WAITS: no.
 */
void maria_read_pad(void)
{
    uint8_t held = pad_held(0);

    g.pad_previous = g.pad_held;
    g.pad_held = held;
    g.pad_pressed = (uint8_t)((held ^ g.pad_previous) & held);
}

/*
 * @routine 01E0:173 MariaClearPadOverrides
 * WHAT IT DOES: Clears the four bytes that force the pad.
 * WAITS: no.
 */
void maria_clear_pad_overrides(void)
{
    unsigned i;

    for (i = 0; i < sizeof g.pad_overrides; i++)
        g.pad_overrides[i] = 0;
}

/*
 * @routine 01E0:134 MariaPadSequence
 * WHAT IT DOES: Follows a sequence of three directions on her pad: each must come within ten frames of the one before, in the
 * order her table gives for the way she faces; the third makes the done flag. A timer that has run out (and the first frame)
 * clears the step and the flag. A direction held that is not the next one leaves the timer to run down.
 * WAITS: no.
 * Note: the third step has never been traced. After it the step reads the table past its three pairs, as the original did.
 */
void maria_pad_sequence(void)
{
    uint8_t direction;

    if (sequence_timer == 0) {
        sequence_step = 0;
        sequence_done = 0;
    } else {
        sequence_timer--;
        direction = g.pad_held & PAD_DIRECTION_BITS;
        if (direction == 0)
            return;
        if (direction != maria_input_table8(MIT_PAD_SEQUENCE, 2u * sequence_step + richter()->facing_left))
            return;
        sequence_step++;
        if (sequence_step == SEQUENCE_STEPS)
            sequence_done++;
    }
    sequence_timer = SEQUENCE_TIME;
}

/* The sequence's step, timer and done flag cleared, with the rest of her work. */
void maria_pad_sequence_clear(void)
{
    sequence_step = 0;
    sequence_timer = 0;
    sequence_done = 0;
}

/* The list of the animation in play: its steps (frames to hold, frame), ending with the $FF or $FE record. */
static MariaAnimationList animation_list(const Object *o)
{
    return maria_animation_list(ANIMATION(o));
}

/*
 * @routine 01E0:1C3 MariaAnimationPoint
 * WHAT IT DOES: Points at the list of the animation in play and at the step in play (animation_list and the doubled step below).
 * WAITS: no.
 */

/* The entry of the step in play: how long, then which frame; a mark of $FE starts the list over. False at the end mark. */
static bool read_entry(Object *o)
{
    for (;;) {
        MariaAnimationStep step = maria_animation_step(animation_list(o), ANIMATION_AT(o));
        uint8_t time = step.frames;

        ANIMATION_TIMER(o) = time;
        if (time == ANIMATION_STOPPED)
            return false;
        if (time != ANIMATION_LOOPS) {
            o->frame = step.frame;
            return true;
        }
        ANIMATION_AT(o) = 0;
    }
}

/*
 * @routine 01E0:190 MariaAnimationTick
 * WHAT IT DOES: Counts down the frame on show; at zero moves to the next step of the list. A timer of $FF means the animation
 * has stopped.
 * WAITS: no.
 */
bool maria_animation_tick(void)
{
    Object *o = richter();

    if (ANIMATION_TIMER(o) == ANIMATION_STOPPED)
        return false;
    if (--ANIMATION_TIMER(o) == 0) {
        ANIMATION_AT(o)++;
        read_entry(o);
    } else {
        o->frame = maria_animation_step(animation_list(o), ANIMATION_AT(o)).frame;
    }
    return true;
}

/*
 * @routine 01E0:1A2 MariaSetAnimation
 * WHAT IT DOES: Starts an animation from its first step.
 * WAITS: no.
 */
void maria_animation_set(uint8_t animation)
{
    Object *o = richter();

    ANIMATION(o) = animation;
    ANIMATION_AT(o) = 0;
    read_entry(o);
}

/*
 * @routine 01DD:018 MariaVecSetAnimation ($A018; the stage's flow calls it for Maria)
 * WHAT IT DOES: The table's entry for maria_animation_set.
 * WAITS: no.
 */
void maria_set_animation(uint8_t animation)
{
    maria_animation_set(animation);
}

/*
 * @routine 01E0:187 MariaAnimationRunning
 * WHAT IT DOES: Steps the animation; says whether it has ended (the timer is $FF).
 * WAITS: no.
 */
bool maria_animation_ended_after_tick(void)
{
    maria_animation_tick();
    return ANIMATION_TIMER(richter()) == ANIMATION_STOPPED;
}

/*
 * @routine 01E0:180 MariaAnimationWait
 * WHAT IT DOES: Steps the animation. Once it has ended it says so; until then it says not, and the routine that called it
 * returns at once (the original dropped its caller's return address, so the caller's own work waited for the end).
 * WAITS: no.
 */
bool maria_animation_wait(void)
{
    return maria_animation_ended_after_tick();
}

/*
 * @routine 01E0:22B MariaCheckTurnWindow
 * WHAT IT DOES: Says whether the state in play lets her turn at the screen's middle (g.door_ready): a table by state, in the
 * first step only, and only on the side of the middle she faces away from.
 * WAITS: no.
 */
void maria_check_turn_window(void)
{
    Object *o = richter();
    bool right_half = (object_px_x(o) & 0x80) != 0;

    g.door_ready = 0;
    if (SUBSTATE(o) != 0)
        return;
    g.door_ready = maria_input_table8(MIT_TURN_STATES, o->state);
    if ((o->facing_left == 0) != right_half)
        g.door_ready = 0;
}

/*
 * @routine 01E0:306 MariaNoteItemPress
 * WHAT IT DOES: Notes that the item button was pressed this frame: the forced press is set to 4.
 * WAITS: no.
 */
void maria_note_item_press(void)
{
    if (g.pad_pressed & PAD_SELECT_PLAYER)
        g.forced_press = ITEM_REQUEST;
}

/*
 * @routine 01E0:312 MariaCheckItemHearts
 * WHAT IT DOES: Says whether she has the hearts the item in hand costs: g.item_ready is $0F if so, else 0.
 * WAITS: no.
 */
void maria_check_item_hearts(void)
{
    g.item_ready = 0;
    if (HEARTS >= maria_input_table8(MIT_ITEM_COSTS, ITEM_IN_HAND))
        g.item_ready = ITEM_READY_VALUE;
}

/*
 * @routine 01E0:4F9 MariaTryItemCrash
 * WHAT IT DOES: The item crash: on a press of the item button with no item of hers out (slots 3 to 14 empty), clears those
 * slots and, if she has the hearts the crash costs, starts its sound and its script and pays the hearts. Says whether it
 * started; when it does not, the forced press is dropped.
 * WAITS: no.
 */
bool maria_try_item_crash(void)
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
        cost = maria_input_table8(MIT_ITEM_COSTS, item);
        if (HEARTS >= cost) {
            list = maria_input_table8(MIT_ITEM_CRASH_LISTS, item);
            if (list != 0)
                list_channel_start(ITEM_CHANNEL, LIST_KIND, list);
            g.item_first_use = 0;
            script = maria_input_table8(MIT_ITEM_CRASH_SCRIPTS, item);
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
 * @routine 01E0:4C3 MariaFindLiveObject
 * WHAT IT DOES: Says whether an object lives in slots 5 to 14, other than one of kind $18: an item of hers is out.
 * WAITS: no.
 * Note: never traced (only MariaUseItem calls it, past its own untraced test).
 */
static bool find_live_object(void)
{
    uint8_t slot;

    for (slot = FIRST_LIVE_SLOT; slot < ITEM_SLOT_END; slot++) {
        uint8_t kind = g.objects[slot].kind;

        if (kind != 0 && kind != KIND_IGNORED)
            return true;
    }
    return false;
}

/* The delay every use of her attack button starts: her button counts again after $10 frames (slot 0's event byte counts down). */
static void start_item_delay(void)
{
    richter()->event_id = ITEM_DELAY;
}

/*
 * @routine 01E0:43A MariaItemUseAll
 * WHAT IT DOES: The use of her attack button when her pad sequence is done: the attack is all of them ($FF), then the delay.
 * WAITS: no.
 * Note: never traced; no script finished a sequence.
 */
static void item_use_all(void)
{
    g.attack_kind = ATTACK_ALL;
    start_item_delay();
}

/* The throw of an item of 2 and up: false where it is not thrown (an item of hers alive, or slots 5 and 8 both taken). */
static bool throw_item(void)
{
    uint8_t item = ITEM_IN_HAND;
    uint8_t list, script;

    if (g.item_first_use != 0) {
        if (find_live_object())
            return false;
        list = maria_input_table8(MIT_ITEM_USE_LISTS, item);
        if (list != 0)
            list_channel_start(ITEM_CHANNEL, LIST_KIND, list);
        g.item_first_use = 0;
        script = maria_input_table8(MIT_ITEM_USE_SCRIPTS, item);
        if (script != 0)
            script_slot_start(ITEM_SCRIPT_SLOT, SCRIPT_KIND, script);
    }
    if (g.objects[SLOT_A].kind != 0) {
        if (HEARTS < maria_input_table8(MIT_ITEM_USE_SECOND_COSTS, item))
            return false;
        if (g.objects[SLOT_B].kind != 0)
            return false;
    }
    g.attack_kind = ATTACK_BY_THROW;
    HEARTS = player_hearts_subtract(HEARTS, maria_input_table8(MIT_ITEM_COSTS, item));
    start_item_delay();
    return true;
}

/* The item's hearts, then its throw (an item of 2 and up with the hearts it costs); else the plain attack, and the delay. */
static void use_item_throw(void)
{
    uint8_t item = ITEM_IN_HAND;

    if (HEARTS >= maria_input_table8(MIT_ITEM_COSTS, item) && item >= ITEM_THROWN_FIRST && throw_item())
        return;
    g.attack_kind = 0;
    start_item_delay();
}

/*
 * @routine 01E0:442 MariaUseItem
 * WHAT IT DOES: Her attack button: unless the delay in slot 0's event byte runs, a new press of button II makes her attack (true)
 * and starts the delay. In the states below 5 with her pad sequence done, g.attack_kind is $FF. With the item direction held and
 * the hearts the item costs, an item of 2 and up is thrown: its sound list and script start once (g.item_first_use) unless an
 * object of hers is alive in slots 5 to 14; a second item needs the second cost, a third is refused (slot 8); the hearts are
 * paid and g.attack_kind says the item is in use. Otherwise it is the plain attack (g.attack_kind 0).
 * WAITS: no.
 * Note: the sequence's arm and the throw have never been traced; no script threw one of her items or finished a sequence.
 */
bool maria_use_item(void)
{
    if (richter()->event_id != 0 || !(g.pad_pressed & PAD_ATTACK_BIT))
        return false;
    if (richter()->state < SEQUENCE_STATES && sequence_done != 0) {
        item_use_all();
        return true;
    }
    if (g.pad_held & PAD_DOWN_HELD) {
        use_item_throw();
        return true;
    }
    g.attack_kind = 0;
    start_item_delay();
    return true;
}

bool maria_use_item_from_throw(void)
{
    use_item_throw();
    return true;
}
