/*
 * maria_objects.c: the small steps Maria's objects share: stopping, marking, the place beside her, the claim of the kind 3
 * companion, starting an animation, the hit test's verdict, and the frames and places some objects take from her.
 *
 * Her objects are slots 1 to 15 of g.objects (slots 1 and 2 her companions, 3 to 15 her attack and items); slot 0 is Maria.
 * Most of these steps have a twin in Richter's objects (player_object_util.c) with her tables and numbers.
 */
#include "player/maria_e2.h"
#include "player/maria_objects_internal.h"
#include "system/channels.h"

enum {
    SLOT_KIND_ITEM4 = 4, SLOT_KIND_ITEM4_EXTRA = 0x0C, ITEM4_EXTRA_KEPT_STATE = 2, KIND_COMPANION = 3,
    HITTER_ALIVE_MASK = 0x80,                       /* bit 7 of an object's health: it has none (the hit does not count) */
    ABOVE_HER = 10, ABOVE_HER_MORE = 3, FRAME_HIGHER = 0x42,
    FRAME_FIRST = 0x45, FRAME_OWN_FIRST = 0x11, FRAME_TABLE_FIRST = 0x53, FRAME_24 = 0x24, FRAME_25 = 0x25,
    EDGE_RIGHT_X = 0x30, EDGE_LEFT_X = 0xD0,
    SCRIPT_SLOT_EFFECTS = 3
};

/*
 * @routine 01E1:30D MariaObjectStopX
 * WHAT IT DOES: Stops an object along X (the same bytes as Richter's RichterObjectStopX).
 * WAITS: no.
 */
void maria_object_stop_x(unsigned slot)
{
    g.objects[slot].vx = 0;
}

/*
 * @routine 01E1:316 MariaObjectStopY
 * WHAT IT DOES: Stops an object along Y (the same bytes as Richter's RichterObjectStopY).
 * WAITS: no.
 */
void maria_object_stop_y(unsigned slot)
{
    g.objects[slot].vy = 0;
}

/*
 * @routine 01E1:314 MariaObjectStop
 * WHAT IT DOES: Stops an object along X and Y.
 * WAITS: no.
 */
void maria_object_stop(unsigned slot)
{
    maria_object_stop_x(slot);
    maria_object_stop_y(slot);
}

/*
 * @routine 01E1:375 MariaObjectMarkOff
 * WHAT IT DOES: Clears bit 4 of an object's sprite attribute (the bit maria_object_mark_on sets).
 * WAITS: no.
 */
void maria_object_mark_off(unsigned slot)
{
    g.objects[slot].sprite_attr &= (uint8_t)~MARIA_OBJECT_MARK;
}

/*
 * @routine 01E1:4BE MariaClearObjectsBut
 * WHAT IT DOES: Empties object slots 1 to 15, except an object of kind 4 and one of kind $0C in state 2 (item 4's); time back to
 * normal and the pad's forced presses off.
 * WAITS: no.
 */
void maria_clear_objects_but(void)
{
    unsigned slot;

    for (slot = MARIA_FIRST_OTHER_SLOT; slot < MARIA_OBJECTS_END; slot++) {
        Object *o = &g.objects[slot];

        if (o->kind == SLOT_KIND_ITEM4)
            continue;
        if (o->kind == SLOT_KIND_ITEM4_EXTRA && o->state == ITEM4_EXTRA_KEPT_STATE)
            continue;
        object_clear(slot);
    }
    g.time_slow_mode = 0;
    g.forced_press = 0;
    g.forced_press_b = 0;
}

/*
 * @routine 01E1:6A5 MariaObjectPlaceByState
 * WHAT IT DOES: Puts a companion (slot 1 or 2) at its place beside her for the state she is in: the (across, down) pair of the
 * places table found by twice the slot less 1 plus the table's start for her state.
 * WAITS: no.
 */
void maria_object_place_by_state(unsigned slot)
{
    unsigned index = (unsigned)(uint8_t)((uint8_t)(slot - 1) << 1) +
                     maria_table8(MT_SLOT_PLACE_BY_STATE, maria()->state);

    maria_object_at_player(slot, (int8_t)maria_table8(MT_SLOT_PLACES, index),
                           (int8_t)maria_table8(MT_SLOT_PLACES, index + 1));
}

/*
 * @routine 01E1:706 MariaClaimKind3Slot
 * WHAT IT DOES: Makes sure a companion of kind 3 is out: slot 1 when it is empty; nothing when slot 1 holds kind 3; else slot 2
 * when it is empty. (The same as Richter's RichterClaimKind3Slot.)
 * WAITS: no.
 */
void maria_claim_kind3_slot(void)
{
    unsigned slot = MARIA_COMPANION_1;

    if (g.objects[MARIA_COMPANION_1].kind != 0) {
        if (g.objects[MARIA_COMPANION_1].kind == KIND_COMPANION)
            return;
        slot = MARIA_COMPANION_2;
        if (g.objects[MARIA_COMPANION_2].kind != 0)
            return;
    }
    object_clear(slot);
    g.objects[slot].kind = KIND_COMPANION;
}

/*
 * @routine 01E1:7CF MariaObjectStartAnimation
 * WHAT IT DOES: Starts an object's animation, gives it sprite set 1, and moves it to its next state.
 * WAITS: no.
 */
void maria_object_start_animation(unsigned slot, uint8_t animation)
{
    maria_object_set_animation(slot, animation);
    g.objects[slot].sprite_set = MARIA_SPRITE_SET_OBJECTS;
    maria_object_next_state(slot);
}

/*
 * @routine 01E2:40B MariaObjectHitByChecked
 * WHAT IT DOES: Whether an object takes the hit its hit test found: the object that hit it (its hit-by slot) must be slot $10 or more,
 * striking (hitbox_on 2) and with health not below zero; then its own hitbox goes off and its wall turns count one down (true).
 * Otherwise its hit result is cleared (false). The hit-by slot is cleared either way.
 * WAITS: no.
 */
bool maria_object_hit_by_checked(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned hitter = HIT_BY_SLOT(o);

    if (hitter >= MARIA_FIRST_ENEMY_SLOT && hitter < OBJECT_SLOTS && g.objects[hitter].hitbox_on == MARIA_STRIKING &&
        (g.objects[hitter].health & HITTER_ALIVE_MASK) == 0) {
        o->hitbox_on = 0;
        HIT_BY_SLOT(o) = 0;
        OBJECT_WALL_TURNS(o)--;
        return true;
    }
    HIT_BY_SLOT(o) = 0;
    OBJECT_HIT_RESULT(o) = 0;
    return false;
}

/*
 * @routine 01E2:616 MariaObjectAbovePlayer
 * WHAT IT DOES: Puts an object's Y ten rows above hers, and three more unless her frame is $42.
 * WAITS: no.
 * UNCLEAR: the second step takes the high byte of the result from HER Y high byte again (the record, and the bytes at $CE30, load
 * her $2C78 and not the object's), so a borrow out of the first step is lost when her Y low byte is below 10. Kept as it is.
 */
void maria_object_above_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t low;

    object_set_px_y(o, (uint16_t)(object_px_y(maria()) - ABOVE_HER));
    if (maria()->frame == FRAME_HIGHER)
        return;
    low = object_px_y_in_screen(o);
    /* the screen is hers less the borrow of this step alone: her screen over the object's low byte (the quirk of the original), less
       ABOVE_HER_MORE as one 16-bit subtraction, whose borrow from the low byte into the screen is that step's borrow */
    object_set_px_y(o, (uint16_t)((object_y_screen(maria()) << 8) + low - ABOVE_HER_MORE));
}

/*
 * @routine 01E2:6D0 MariaObjectFrameFromPlayer
 * WHAT IT DOES: Gives an object the frame that goes with hers (her frame less $45, plus $11), shown on odd counts of g.wave_counter
 * only (frame 0 on even ones).
 * WAITS: no.
 */
void maria_object_frame_from_player(unsigned slot)
{
    g.objects[slot].frame = (uint8_t)(maria()->frame - FRAME_FIRST + FRAME_OWN_FIRST);
    if ((g.wave_counter & 0x01) == 0)
        g.objects[slot].frame = 0;
}

/*
 * @routine 01E2:7B5 MariaObjectVelocityFromWork
 * WHAT IT DOES: Points an object along its fly angle at its fly speed (8.8).
 * WAITS: no.
 */
void maria_object_velocity_from_work(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_set_velocity(o, velocity_from_angle(OBJECT_FLY_ANGLE(o), object_fly_speed(o)));
}

/*
 * @routine 01E3:26B MariaStartScriptSlot3
 * WHAT IT DOES: Starts a script in script slot 3 as kind 5, unless slot 3 is in use.
 * WAITS: no.
 */
void maria_start_script_slot3(uint8_t script)
{
    (void)script_slot_start_sole(SCRIPT_SLOT_EFFECTS, script);
}

/*
 * @routine 01E3:33F MariaObjectFarOffScreen
 * WHAT IT DOES: Says whether an object is more than $30 pixels off the screen: false when its X is under 256 (on the screen);
 * for $FF (the screen to the left) true when its X low byte is below $D0; for any other (past the right edge) true from $30 on.
 * WAITS: no.
 */
bool maria_object_far_off_screen(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_px_x(o) < 0x100)
        return false;
    if (object_x_screen(o) == 0xFF)
        return object_px_x_in_screen(o) < EDGE_LEFT_X;
    return object_px_x_in_screen(o) >= EDGE_RIGHT_X;
}

/*
 * @routine 01E3:35D MariaObjectFrame24Next
 * WHAT IT DOES: Gives an object frame $24, clears g.crash_meeting, and moves the object to its next state.
 * WAITS: no.
 */
void maria_object_frame24_next(unsigned slot)
{
    g.objects[slot].frame = FRAME_24;
    g.crash_meeting = 0;
    maria_object_next_state(slot);
}

/*
 * @routine 01E3:38C MariaObjectFrameByPlayerFrame
 * WHAT IT DOES: Gives an object the frame the table pairs with hers (from her frame $53 on).
 * WAITS: no.
 */
void maria_object_frame_by_player_frame(unsigned slot)
{
    g.objects[slot].frame = maria_table8(MT_FRAME_BY_PLAYER_FRAME, (uint8_t)(maria()->frame - FRAME_TABLE_FIRST));
}

/*
 * @routine 01E3:3BE MariaObjectFrame25
 * WHAT IT DOES: Gives an object frame $25.
 * WAITS: no.
 */
void maria_object_frame25(unsigned slot)
{
    g.objects[slot].frame = FRAME_25;
}
