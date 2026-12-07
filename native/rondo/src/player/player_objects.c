/*
 * player_objects.c: the frame of the objects Richter owns: the two companions of slots 1 and 2 (the puffs that trail him
 * and flash where he is hit), and the dispatch of slots 3 to 15 by the kind each holds. The kinds themselves are in
 * player_whip.c (the whip, its spark, kind 7), player_items_objects.c (the thrown items) and player_crashes.c (the item
 * crashes); the pieces of his death are in player_death.c.
 *
 * Kinds by what the kind byte holds (the original's table of 23 handlers, kinds 0 to $16): 0 and $15 none, 1 the whip, 2 and 3 thrown items,
 * 4 the flask, 5 and $0C the axe's arcs, 6 and $10 the crashes of the stopwatch kind, 7 held items, 8 the chain, 9 a trail of
 * kind 3, $0A a flame, $0B and $0D to $14 the other crashes, $16 the whip's spark.
 */
#include <stdio.h>
#include <stdlib.h>

#include "player/player_objects_internal.h"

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
    SUB_MODE_ENDING = 3,
    FIRST_SCREEN_LAST_ROW = 0xFF,       /* a row past it is off the first screen down */
    /* the kinds of the original's tables (RichterCompanionKinds: five words, kinds 0 to 4; RichterObjectKinds: 23 words, kinds 0 to $16) */
    KIND_NONE = 0, KIND_WHIP = 1, KIND_ITEM_2 = 2, KIND_ITEM_3 = 3, KIND_ITEM_4 = 4, KIND_ITEM_5 = 5, KIND_CRASH_6 = 6,
    KIND_HELD_7 = 7, KIND_CHAIN = 8, KIND_TRAIL_9 = 9, KIND_FLAME = 10, KIND_CRASH_11 = 11, KIND_ARC_12 = 12, KIND_CRASH_13 = 13,
    KIND_CRASH_14 = 14, KIND_CRASH_15 = 15, KIND_CRASH_16 = 16, KIND_CRASH_17 = 17, KIND_CRASH_18 = 18, KIND_CRASH_19 = 19,
    KIND_CRASH_20 = 20, KIND_NONE_LAST = 0x15, KIND_SPARK = 0x16,
    COMPANION_KINDS = 5, OBJECT_KINDS = 23,
    KIND_ENTRY_MASK = 0x7F              /* the kind << 1 in a byte keeps the kind's low seven bits */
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
        /* RichterCompanionKind1, state 1: Y's low byte alone is written (his Y low byte plus the offset less the rise, wrapping in the
           byte); the screen number state 0 gave it and the fraction stay, as the part operation keeps them */
        object_set_px_y_in_screen(o, (uint8_t)((uint8_t)-COMPANION_RISE(o) + player_companion_place_y(index) + object_px_y_in_screen(him)));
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
    object_set_px_y(o, (uint16_t)(object_px_y(him) + player_companion_place_y(index)));
    /* RichterCompanionKind1, state 0: X's low byte alone is written (his X low byte plus the offset, wrapping in the byte); the rest of
       X stays as it was */
    object_set_px_x_in_screen(o, (uint8_t)(object_px_x_in_screen(him) + player_companion_place_x(index)));
    /* The terrain $10 below him, on the first screen: a hit on a marked tile holds it there. */
    below = (unsigned)object_px_y_in_screen(him) + COMPANION_PLACE_DROP;
    if (below > FIRST_SCREEN_LAST_ROW)  /* RichterCompanionKind1: the add of $10 to his Y low byte carried: nothing is read */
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
    unsigned pair = (unsigned)(uint8_t)(slot - 1) + player_object_companion_state_place(richter()->state);
    PlayerCompanionPlace place = player_object_companion_place(pair);

    player_object_at_player(slot, place.across, place.down);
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
    /* RichterCompanionByKind: index = OBJ_KIND << 1 in a byte, so bit 7 of the kind is dropped and kind $81 runs kind 1's entry */
    switch (g.objects[slot].kind & KIND_ENTRY_MASK) {
    case KIND_NONE:                     /* the table's word is RichterObjectSlot (C409), which only gives the slot */
        break;
    case KIND_WHIP:
    case KIND_ITEM_2:
        companion_kind1(slot);
        break;
    case KIND_ITEM_3:
        companion_kind3(slot);
        break;
    case KIND_ITEM_4:
        companion_kind4(slot);
        break;
    default:
        /* RichterCompanionKinds (0xC340, sector $1BD off $340) has five words, kinds 0 to 4: C409 C241 C241 C2F7 C34A; the words after
           them (D9A6, A8BD) are not companion handlers */
        fprintf(stderr, "player_companion_by_kind: kind %u (entry %u) in slot %u, the table has %u kinds (0 to 4)\n",
                (unsigned)g.objects[slot].kind, (unsigned)(g.objects[slot].kind & KIND_ENTRY_MASK), slot, (unsigned)COMPANION_KINDS);
        exit(1);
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

    for (slot = FIRST_OWN_SLOT; slot != COMPANIONS_END; slot++)
        player_companion_by_kind(slot);
}

/*
 * @routine 01BD:3B4 RichterObjectByKind
 * WHAT IT DOES: Runs an object of slots 3 to 15 by its kind (the original's 23 handlers by twice the kind).
 * WAITS: no.
 */
static void object_by_kind(unsigned slot)
{
    /* RichterObjectByKind: index = OBJ_KIND << 1 in a byte, so bit 7 of the kind is dropped and kind $83 runs kind 3's entry */
    switch (g.objects[slot].kind & KIND_ENTRY_MASK) {
    case KIND_NONE:                     /* the table's word is RichterObjectSlot (C409), which only gives the slot */
    case KIND_NONE_LAST:                /* and kind $15's is RichterObjectSlotLast (DA3D), the same bytes */
        break;
    case KIND_WHIP: player_whip_frame(slot); break;
    case KIND_ITEM_2: player_kind2_frame(slot); break;
    case KIND_ITEM_3: player_kind3_frame(slot); break;
    case KIND_ITEM_4: player_kind4_frame(slot); break;
    case KIND_ITEM_5: player_kind5_frame(slot); break;
    case KIND_CRASH_6: player_kind6_frame(slot); break;
    case KIND_HELD_7: player_kind7_frame(slot); break;
    case KIND_CHAIN: player_kind8_frame(slot); break;
    case KIND_TRAIL_9: player_kind9_frame(slot); break;
    case KIND_FLAME: player_kind10_frame(slot); break;
    case KIND_CRASH_11: player_kind11_frame(slot); break;
    case KIND_ARC_12: player_kind12_frame(slot); break;
    case KIND_CRASH_13: player_kind13_frame(slot); break;
    case KIND_CRASH_14: player_kind14_frame(slot); break;
    case KIND_CRASH_15: player_kind15_frame(slot); break;
    case KIND_CRASH_16: player_kind16_frame(slot); break;
    case KIND_CRASH_17: player_kind17_frame(slot); break;
    case KIND_CRASH_18: player_kind18_frame(slot); break;
    case KIND_CRASH_19: player_kind19_frame(slot); break;
    case KIND_CRASH_20: player_kind20_frame(slot); break;
    case KIND_SPARK: player_kind22_frame(slot); break;
    default:
        /* RichterObjectKinds (0xC3BE, sector $1BD off $3BE) has 23 words, kinds 0 to $16: C409 C40C C57C C64D CB6C C858 C991 CB01
           D0BA C83B CE13 CF0C D05F D2DE D41A D4DA D5AD D6A5 D6EC D86F D945 DA3D C56E; the words after them (EFA9, 183D) are not
           handlers */
        fprintf(stderr, "player_objects: kind %u (entry %u) in slot %u, the table has %u kinds (0 to $16)\n",
                (unsigned)g.objects[slot].kind, (unsigned)(g.objects[slot].kind & KIND_ENTRY_MASK), slot, (unsigned)OBJECT_KINDS);
        exit(1);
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
