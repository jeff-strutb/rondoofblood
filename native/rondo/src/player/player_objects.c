/*
 * player_objects.c: the frame of the objects Richter owns: the two companions of slots 1 and 2 (the puffs that trail him
 * and flash where he is hit), and the dispatch of slots 3 to 15 by the kind each holds. The kinds themselves are in
 * player_whip.c (the whip, its spark, kind 7), player_items_objects.c (the thrown items) and player_crashes.c (the item
 * crashes); the pieces of his death are in player_death.c.
 *
 * Kinds by what the kind byte holds (the original's table of 23 handlers): 0 and $15 none, 1 the whip, 2 and 3 thrown items,
 * 4 the flask, 5 and $0C the axe's arcs, 6 and $10 the crashes of the stopwatch kind, 7 held items, 8 the chain, 9 a trail of
 * kind 3, $0A a flame, $0B and $0D to $14 the other crashes, $16 the whip's spark.
 */
#include "player/player_objects_internal.h"
#include "player/player_place.h"

enum {
    COMPANIONS_END = 3,                 /* slots 1 and 2 */
    COMPANION_ANIMATION = 0x11,
    COMPANION_ANIMATION_CRASH = 0x1B,
    COMPANION_PLACE_DROP = 0x10,        /* how far below him the terrain is read for the flash companion's hold */
    COMPANION_MARK_BIT = 0x08,          /* the tile attribute bit that holds the companion in place for $10 frames */
    COMPANION_HOLD_FRAMES = 0x10,
    COMPANION_HIT_TIMER_END = 8,        /* his hit timer below which the flash companion is done */
    COMPANION_END_SCRIPT = 8,
    COMPANION_KIND3_FRAME = 0x14,
    COMPANION_KIND3_FRAMES = 0x80,
    SUB_MODE_ENDING = 3
};

/*
 * @routine 01BD:241 RichterCompanionKind1
 * WHAT IT DOES: Slot 1 or 2 holding kind 1 or 2, the flash where he is hit. State 0: when its timer runs out (or was 0),
 * animation $11, sprite set 3, state 1, its place from his by the offsets of the tables (by the slot less 1 and bit 1 of the
 * frame count, kept in COMPANION_PLACE), and its timer $10 when the stage's terrain $10 below him has bit 3. State 1: when the timer
 * runs out, hit script 8 and the slot is emptied; otherwise it rises with COMPANION_RISE, and once its animation ends goes back to
 * state 0 unless his hit timer is below 8, his invincibility runs, or the game is in sub-mode 3 (then it is emptied).
 * WAITS: no.
 */
static void companion_kind1(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *him = richter();
    uint8_t index;
    unsigned below;

    if (o->state != 0) {
        if (o->anim_timer != 0 && --o->anim_timer == 0) {
            player_start_hit_script(COMPANION_END_SCRIPT);
            object_clear(slot);
            return;
        }
        index = COMPANION_PLACE(o);
        /* Y: the low byte only, as the original wrote it; state 0 set the whole Y (his whole Y plus the offset, so the screen number is 1
           when he is low on the screen) and the fraction, and both stay: run-time state, kept by the named operation */
        object_set_px_y_in_screen(o, (uint8_t)((uint8_t)-COMPANION_RISE(o) + player_table8(PT_COMPANION_PLACE_Y, index) + object_px_y_in_screen(him)));
        COMPANION_RISE(o)++;
        if (!player_object_animation_wait(slot))
            return;
        if (HIT_TIMER(him) < COMPANION_HIT_TIMER_END || g.invincible_timer != 0 || g.game_sub_mode == SUB_MODE_ENDING) {
            object_clear(slot);
            return;
        }
        COMPANION_RISE(o) = 0;
        o->state = 0;
        return;
    }
    if (o->anim_timer != 0 && --o->anim_timer != 0)
        return;
    player_object_animation_set(slot, COMPANION_ANIMATION);
    o->sprite_set = SPRITE_SET_COMPANION;
    o->state++;
    index = (uint8_t)((g.frame_tick & 0x02) | (uint8_t)(slot - 1));
    COMPANION_PLACE(o) = index;
    object_set_px_y(o, (uint16_t)(object_px_y(him) + player_table8(PT_COMPANION_PLACE_Y, index)));
    /* slots 1 and 2 are emptied by every routine that gives them a kind, are not scrolled (under $10), and their X is written only
       here: its screen byte and fraction stay 0, so the low-byte write is the whole X */
    o->x = (uint32_t)(uint8_t)(object_px_x_in_screen(him) + player_table8(PT_COMPANION_PLACE_X, index)) << 8;
    /* The terrain $10 below him, on the first screen: a hit on a marked tile holds it there. */
    below = (unsigned)object_px_y_in_screen(him) + COMPANION_PLACE_DROP;
    if (below > 0xFF)
        return;
    if ((stage_tile_read(object_px_x_in_screen(him), (uint16_t)below).answer & COMPANION_MARK_BIT) != 0)
        o->anim_timer = COMPANION_HOLD_FRAMES;
}

/*
 * @routine 01BD:2F7 RichterCompanionKind3
 * WHAT IT DOES: Slot 1 or 2 holding kind 3: emptied while he is in state 9 (hurt); state 0 takes his sprite flip, goes to his
 * place, sprite set 3, frame $14, timer $80; state 1 stays at his place, marked, and is emptied when the timer runs out.
 * WAITS: no.
 */
static void companion_kind3(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (richter()->state == STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (o->state != 0) {
        player_object_at_player_place(slot);
        player_object_mark_on(slot);
        if (--o->anim_timer == 0)
            object_clear(slot);
        return;
    }
    player_object_take_flip(slot);
    player_object_at_player_place(slot);
    o->sprite_set = SPRITE_SET_COMPANION;
    o->frame = COMPANION_KIND3_FRAME;
    o->anim_timer = COMPANION_KIND3_FRAMES;
    player_object_next_state(slot);
}

/*
 * @routine 01BD:36E RichterCompanionAtPlayer
 * WHAT IT DOES: Puts a kind 4 companion at him by the slot and his state: the (across, down) offsets at twice the slot less 1
 * plus the table's place for his state.
 * WAITS: no.
 */
static void companion_at_player(unsigned slot)
{
    unsigned index = (unsigned)(uint8_t)((uint8_t)(slot - 1) << 1) +
                     player_object_table8(POT_COMPANION_PLACE_BY_STATE, richter()->state);

    player_object_at_player(slot, (int8_t)player_object_table8(POT_COMPANION_PLACES, index),
                            (int8_t)player_object_table8(POT_COMPANION_PLACES, index + 1));
}

/*
 * @routine 01BD:34A RichterCompanionKind4
 * WHAT IT DOES: Slot 1 or 2 holding kind 4: state 0 takes his facing, marked, put at him, sprite set 3, animation $1B, state 1;
 * state 1 moves with the scroll and stays at him while the animation runs, emptied at its end.
 * WAITS: no.
 */
static void companion_kind4(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        player_object_scroll_and_move(slot);
        if (player_object_animation_ended_after_tick(slot)) {
            object_clear(slot);
            return;
        }
        companion_at_player(slot);
        return;
    }
    player_object_from_player(slot);
    player_object_mark_on(slot);
    companion_at_player(slot);
    o->sprite_set = SPRITE_SET_COMPANION;
    player_object_animation_set(slot, COMPANION_ANIMATION_CRASH);
    player_object_next_state(slot);
}

/*
 * @routine 01BD:338 RichterCompanionByKind
 * WHAT IT DOES: Runs slot 1's or 2's handler by its kind: none for 0, the flash for 1 and 2, kind 3, kind 4.
 * WAITS: no.
 */
void player_companion_by_kind(unsigned slot)
{
    switch (g.objects[slot].kind) {
    case 1:
    case 2:
        companion_kind1(slot);
        break;
    case 3:
        companion_kind3(slot);
        break;
    case 4:
        companion_kind4(slot);
        break;
    default:                            /* 0 is empty; the original's table has five words and no others */
        break;
    }
}

/*
 * @routine 01BD:32C RichterCompanions
 * WHAT IT DOES: Runs slots 1 and 2.
 * WAITS: no.
 */
static void companions(void)
{
    unsigned slot;

    for (slot = FIRST_OWN_SLOT; slot != COMPANIONS_END; slot++) {
        g.richter_object = (uint8_t)slot;
        player_companion_by_kind(slot);
    }
}

/*
 * @routine 01BD:3B4 RichterObjectByKind
 * WHAT IT DOES: Runs an object of slots 3 to 15 by its kind (the original's 23 handlers by twice the kind).
 * WAITS: no.
 */
static void object_by_kind(unsigned slot)
{
    g.richter_object = (uint8_t)slot;
    switch (g.objects[slot].kind) {
    case 1: player_whip_frame(slot); break;
    case 2: player_kind2_frame(slot); break;
    case 3: player_kind3_frame(slot); break;
    case 4: player_kind4_frame(slot); break;
    case 5: player_kind5_frame(slot); break;
    case 6: player_kind6_frame(slot); break;
    case 7: player_kind7_frame(slot); break;
    case 8: player_kind8_frame(slot); break;
    case 9: player_kind9_frame(slot); break;
    case 10: player_kind10_frame(slot); break;
    case 11: player_kind11_frame(slot); break;
    case 12: player_kind12_frame(slot); break;
    case 13: player_kind13_frame(slot); break;
    case 14: player_kind14_frame(slot); break;
    case 15: player_kind15_frame(slot); break;
    case 16: player_kind16_frame(slot); break;
    case 17: player_kind17_frame(slot); break;
    case 18: player_kind18_frame(slot); break;
    case 19: player_kind19_frame(slot); break;
    case 20: player_kind20_frame(slot); break;
    case 22: player_kind22_frame(slot); break;
    default:                            /* 0 and $15 do nothing; no object has a kind past $16 */
        player_object_empty(slot);
        break;
    }
}

/*
 * @routine 01BD:3A7 RichterObjects
 * WHAT IT DOES: One frame of Richter's objects: slots 1 and 2 as companions, then each of slots 3 to 15 by its kind.
 * WAITS: no.
 */
WaitRun player_objects(void)
{
    unsigned slot;

    companions();
    for (slot = SLOT_WHIP; slot != END_OWN_SLOT; slot++)
        object_by_kind(slot);
    return WAIT_DONE;
}
