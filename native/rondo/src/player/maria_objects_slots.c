/*
 * maria_objects_slots.c: Maria's companions, the objects in slots 1 and 2 (the flash where she is hit, the one she leaves where
 * she is, the ones that go with her item 4), their handlers by kind, and the wait on an object's animation that ends its caller.
 *
 * Richter's companions are the twins of these (player_objects.c): kind 1 with her animation 3 and her offsets, kind 3 with
 * sprite set 1 and frame $2B, kind 4 with her places.
 */
#include "player/maria_e2.h"
#include "player/maria_objects_internal.h"
#include "system/fault.h"
#include "world/world.h"

/* The flash of kinds 1 and 2 (her companions): the rows it has risen, and its index into the companion offsets tables. */
#define COMPANION_ROWS(o) (MARIA_OBJECT_OWN(o)->companion_rows)
#define COMPANION_INDEX(o) (MARIA_OBJECT_OWN(o)->companion_index)

enum {
    COMPANION_ANIMATION = 3, COMPANION_FOOT_ROWS = 0x10, COMPANION_ON_FLOOR = 0x08, COMPANION_HOLD = 0x10,
    COMPANION_END_SCRIPT = 8, COMPANION_HIT_TIMER = 8, SUB_MODE_ENDING = 3,
    KIND3_SPRITE_SET = 1, KIND3_FRAME = 0x2B, KIND3_TIMER = 0x80, KIND4_SPRITE_SET = 3, KIND4_ANIMATION = 0x13,
    ANIMATION_STOPPED = 0xFF,
    COMPANION_KINDS = 6                 /* the words of MariaCompanionHandlers */
};

/*
 * @routine 01E4:584 MariaObjectAnimationWait
 * WHAT IT DOES: Steps an object's animation. When it has ended, or shows frame 0, it says so (true) and the routine that called it
 * goes on; until then it says not (false), and that routine returns at once: the original dropped its caller's return address, so
 * the caller's own work waited for the end.
 * WAITS: no.
 */
bool maria_object_animation_wait(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_animation_tick(slot);
    /* The tick leaves its zero flag set when the animation has stopped (its timer is $FF) or the frame it shows is 0. */
    return ANIMATION_TIMER(o) == ANIMATION_STOPPED || o->frame == 0;
}

/*
 * @routine 01E1:52F MariaObjectAtPlayerPlace
 * WHAT IT DOES: Puts an object exactly where she is (the same bytes as Richter's RichterObjectAtPlayerPlace).
 * WAITS: no.
 */
void maria_object_at_player_place(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_set_px_x(o, object_px_x(maria()));
    object_set_px_y(o, object_px_y(maria()));
}

/*
 * @routine 01E1:58D MariaObjectKind1
 * WHAT IT DOES: The handler of her companions of kinds 1 and 2, the flash where she is hit. State 0: when its timer (anim_timer)
 * runs out or was 0, animation 3, sprite set 3, state 1, a place beside her by the slot and bit 1 of the frame count (kept in
 * its offset index; the companion offsets tables), and a read of the terrain $10 rows below her: with bit 3 on it the timer is set to $10.
 * State 1: when the timer runs out, hit script 8 and the slot is emptied; otherwise it rises from its place one row a frame more
 * (its row count) while its animation runs; when the animation ends it goes back to state 0, unless her hit timer is
 * below 8, her invincibility runs or the game is in sub-mode 3 (then it is emptied).
 * WAITS: no.
 * UNCLEAR: the terrain read's point. The record (and the bytes at $C5DA..$C5E8) gives it the Y high byte as the low byte's sum with
 * its carry added, that is the sum itself (plus the carry of its add), where Richter's twin gives 0. Written as the bytes have it. The branch
 * that skips the read on a carry out of that second add is the reference's own `if (s.carry) return`: the carry of the first add
 * leaves the low byte at $0F or less, so low plus the carry never passes $FF.
 */
static void companion_kind1(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *she = maria();
    uint8_t index;
    unsigned sum, low, high;

    if (o->state != 0) {
        if (o->anim_timer != 0 && --o->anim_timer == 0) {
            maria_start_hit_script(COMPANION_END_SCRIPT);
            object_clear(slot);
            return;
        }
        index = COMPANION_INDEX(o);
        /* Y: the low byte only, as the original wrote it; state 0 set the whole Y (her whole Y plus the offset, so the screen number is 1
           when she is low on the screen) and the fraction, and both stay: run-time state, kept by the named operation */
        if (world_goes_on_above())      /* she may be over the screen's top */
            object_set_px_y(o, (uint16_t)(object_px_y(she) + (int8_t)maria_companion_y_offset(index) - COMPANION_ROWS(o)));
        else
            object_set_px_y_in_screen(o, (uint8_t)(object_px_y_in_screen(she) + maria_companion_y_offset(index) - COMPANION_ROWS(o)));
        COMPANION_ROWS(o)++;
        if (!maria_object_animation_wait(slot))
            return;
        if (she->anim_timer >= COMPANION_HIT_TIMER && g.invincible_timer == 0 && g.game_sub_mode != SUB_MODE_ENDING) {
            COMPANION_ROWS(o) = 0;
            o->state = 0;
            return;
        }
        object_clear(slot);
        return;
    }
    if (o->anim_timer != 0 && --o->anim_timer != 0)
        return;
    maria_object_set_animation(slot, COMPANION_ANIMATION);
    o->sprite_set = MARIA_SPRITE_SET_COMPANION;
    o->state++;
    index = (uint8_t)((g.frame_tick & 0x02) | (uint8_t)(slot - 1));
    COMPANION_INDEX(o) = index;
    object_set_px_y(o, (uint16_t)(object_px_y(she) + maria_companion_y_offset(index)));
    /* slots 1 and 2 are emptied by every routine that gives them a kind, are not scrolled (under $10), and their X is written only
       here: its screen byte and fraction stay 0, so the low-byte write is the whole X */
    object_set_px_x(o, (uint8_t)(object_px_x_in_screen(she) + maria_companion_x_offset(index)));
    /* the reference (maria_objects_slots.c MariaObjectKind1): the point's low byte is her Y low byte plus $10 (temp02), its high byte
       that low byte plus the add's carry (temp03, an `ADC #0` of the low byte's sum); a carry out of that second add returns */
    sum = (unsigned)object_px_y_in_screen(she) + COMPANION_FOOT_ROWS;
    low = sum & 0xFF;
    high = low + (sum >> 8);
    if (high > 0xFF)
        return;
    if ((stage_tile_read(object_px_x_in_screen(she), (uint16_t)(high * 0x100u + low)).answer & COMPANION_ON_FLOOR) != 0)
        o->anim_timer = COMPANION_HOLD;
}

/*
 * @routine 01E1:645 MariaObjectKind3
 * WHAT IT DOES: The handler of her companion of kind 3: emptied when she is hit (her state 9). State 0: takes her sprite flip, goes
 * where she is, sprite set 1, frame $2B, timer $80, state 1. State 1: stays where she is, marked, until its timer runs out, then
 * is emptied.
 * WAITS: no.
 */
static void companion_kind3(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (maria()->state == MARIA_STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (o->state == 0) {
        maria_object_take2fe8(slot);
        maria_object_at_player_place(slot);
        o->sprite_set = KIND3_SPRITE_SET;
        o->frame = KIND3_FRAME;
        o->anim_timer = KIND3_TIMER;
        maria_object_next_state(slot);
        return;
    }
    maria_object_at_player_place(slot);
    maria_object_mark_on(slot);
    if (--o->anim_timer == 0)
        object_clear(slot);
}

/*
 * @routine 01E1:67A MariaObjectKind4
 * WHAT IT DOES: The handler of her companions of kinds 4 and 5: emptied when she is hit (her state 9). State 0: takes her facing and
 * sprite flip, marked, at its place beside her, sprite set 3, animation $13, state 1. State 1: moved with the scroll, and put at
 * its place beside her while its animation runs; emptied when it ends.
 * WAITS: no.
 */
static void companion_kind4(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (maria()->state == MARIA_STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (o->state == 0) {
        maria_object_from_player(slot);
        maria_object_mark_on(slot);
        maria_object_place_by_state(slot);
        o->sprite_set = KIND4_SPRITE_SET;
        maria_object_set_animation(slot, KIND4_ANIMATION);
        maria_object_next_state(slot);
        return;
    }
    maria_object_move(slot);
    if (maria_object_animation_running(slot)) {
        object_clear(slot);
        return;
    }
    maria_object_place_by_state(slot);
}

/*
 * @routine 01E1:6EF MariaRunCompanionKind
 * @routine 01E1:6E3 MariaRunCompanions
 * WHAT IT DOES: Runs her companions in slots 1 and 2, each by its kind: none for 0, the flash for 1 and 2, kind 3, kind 4 for 4 and 5.
 * (The record's table of handlers has six words, kinds 0 to 5, MariaCompanionHandlers at $C6F7.)
 * WAITS: no.
 */
void maria_run_companions(void)
{
    unsigned slot;

    for (slot = MARIA_COMPANION_1; slot != MARIA_COMPANIONS_END; slot++) {
        g.richter_object = (uint8_t)slot;
        switch (g.objects[slot].kind) {
        case 1:
        case 2:
            companion_kind1(slot);
            break;
        case 3:
            companion_kind3(slot);
            break;
        case 4:
        case 5:
            companion_kind4(slot);
            break;
        case 0:                                         /* the table's word is MariaObjectSlot ($C703): nothing */
            break;
        default:
            /* MariaCompanionHandlers ($C6F7, read from the disc) has six words, $C703, $C58D, $C58D, $C645, $C67A and $C67A; what
               follows ($D9A6, $DA60) is not entries: a kind from 6 on has no routine in the original */
            fault("maria_run_companions", "kind", g.objects[slot].kind, COMPANION_KINDS);
            break;
        }
    }
}
