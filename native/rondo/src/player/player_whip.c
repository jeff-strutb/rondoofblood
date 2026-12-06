/*
 * player_whip.c: Richter's whip (kind 1, slot 3), the spark where it strikes (kind $16, slot 4), and what he holds out while
 * he attacks with an item of the held kind (kind 7), with the companion of kind 3 they share.
 *
 * The whip is made while he attacks: it takes his place and facing, shows the animation his state gives it, and is emptied when
 * the animation ends or his attack does. Held down long enough it charges and flashes.
 */
#include "player/player_objects_internal.h"

enum {
    WHIP_HIT_KIND = 5,                  /* the hit the whip gives (the stage's hit-handler index) */
    WHIP_NO_ANIMATION = 0xFF,           /* the whip's animation for a state he does not whip in */
    WHIP_CHARGED = 0x0E,                /* the count from which the charged colours show */
    WHIP_TOP = 0x28,                    /* above this row the whip is marked */
    KIND_SPARK = 0x16, SPARK_FRAME = 0x7D, SPARK_ANIMATION = 0x1A,
    CHARGE_COLOURS = 2,                 /* the charge pads' bytes from this one on hold the charged colours */
    KIND7_FRAME_STEP = 5,               /* his animation's step at which kind 7 appears */
    KIND7_HIT_KIND = 0x0D,
    KIND_COMPANION3 = 3,
    COMPANION_1 = 1, COMPANION_2 = 2
};

/*
 * @routine 01BD:52B RichterWhipSpark
 * WHAT IT DOES: A spark where the whip struck, unless slot 4 is in use: the middle of the stage's report of the hit (its boxes),
 * kind $16 in the next slot, frame $7D, sprite set 1, animation $1A.
 * WAITS: no.
 */
static void whip_spark(unsigned slot)
{
    unsigned x, y, spark;

    /* Across: the far edge and the near edge averaged, then the near edge again; down: the two averaged. */
    x = ((g.stage_hit_report[2] + g.stage_hit_report[0]) >> 1);
    x = (x + g.stage_hit_report[0]) >> 1;
    y = ((g.stage_hit_report[3] + g.stage_hit_report[1]) >> 1);
    if (g.objects[SLOT_SPARK].kind != 0)
        return;
    spark = slot + 1;
    object_clear(spark);
    g.objects[spark].kind = KIND_SPARK;
    /* the slot was just emptied by object_clear (screen byte and fraction 0), so the place is the low bytes alone */
    g.objects[spark].x = (uint32_t)(uint8_t)x << 8;
    g.objects[spark].y = (uint32_t)(uint8_t)y << 8;
    g.objects[spark].frame = SPARK_FRAME;
    g.objects[spark].sprite_set = SPRITE_SET_PLAYER_OBJECTS;
    player_object_animation_set(spark, SPARK_ANIMATION);
}

/*
 * @routine 01BD:512 RichterWhipStrike
 * WHAT IT DOES: When the object that tested the whip is an enemy (slot $10 up) with its hitbox striking (2 or more), makes the
 * spark and notes that the whip has struck; then clears the slot of the object that hit it.
 * WAITS: no.
 */
static void whip_strike(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t hitter = HIT_BY_SLOT(o);

    if (hitter >= SLOT_FIRST_ENEMY && g.objects[hitter].hitbox_on >= STRIKING) {
        whip_spark(slot);
        g.whip_struck = 1;
    }
    HIT_BY_SLOT(o) = 0;
}

/*
 * @routine 01BD:40C RichterWhipFrame
 * WHAT IT DOES: The whip, kind 1. In state 0: hit kind 5, his facing and place, and the animation for his state (the table
 * of whip animations) started. After that: unmarked, his facing, its charge counted and checked, his place, the animation by his
 * state (none, $FF, empties it); emptied unless he is at step 1 (attacking) and the animation runs; then quickened, its sprite
 * attribute for a charge from the count's $0E on, flashed, struck, its hitbox on; marked while it is above row $28.
 * WAITS: no.
 */
void player_whip_frame(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t animation;

    if (o->state == 0) {
        HIT_KIND(o) = WHIP_HIT_KIND;
        player_object_from_player(slot);
        player_object_at_player_place(slot);
        player_object_start_animation(slot, player_table8(PT_WHIP_ANIMATIONS, richter()->state));
        return;
    }
    player_object_mark_off(slot);
    player_object_from_player(slot);
    OUT_COUNT(o)++;                             /* how long it has been out: the charge's count */
    player_object_charge(slot);
    player_object_at_player_place(slot);
    animation = player_table8(PT_WHIP_ANIMATIONS, richter()->state);
    ANIMATION(o) = animation;
    if (animation == WHIP_NO_ANIMATION || SUBSTATE(richter()) != PLAYER_STEP_ATTACK) {
        object_clear(slot);
        return;
    }
    player_object_quicken(slot);
    if (player_object_animation_ended_after_tick(slot)) {
        object_clear(slot);
        return;
    }
    if (OUT_COUNT(o) >= WHIP_CHARGED)
        o->sprite_attr = (uint8_t)(player_table8(PT_CHARGE_PADS, CHARGE_COLOURS + (uint8_t)(OUT_COUNT(o) - WHIP_CHARGED)) | 0x80);
    player_object_flash(slot);
    whip_strike(slot);
    player_object_hitbox_on(slot);
    if (object_px_y_in_screen(o) < WHIP_TOP)
        player_object_mark_on(slot);
}

/*
 * @routine 01BD:56E RichterKind22Frame
 * WHAT IT DOES: Kind $16, the whip's spark: moves with the scroll until its animation ends, then is emptied.
 * WAITS: no.
 */
void player_kind22_frame(unsigned slot)
{
    player_object_scroll_and_move(slot);
    if (player_object_animation_ended_after_tick(slot))
        object_clear(slot);
}

/*
 * @routine 01C0:045 RichterClaimKind3Slot
 * WHAT IT DOES: Makes sure a companion of kind 3 is out: slot 1 when it is empty; nothing when slot 1 holds kind 3; else slot 2
 * when it is empty. (The same bytes as Maria's MariaClaimKind3Slot, at his address.)
 * WAITS: no.
 */
void player_claim_kind3_slot(void)
{
    unsigned slot = COMPANION_1;

    if (g.objects[COMPANION_1].kind != 0) {
        if (g.objects[COMPANION_1].kind == KIND_COMPANION3)
            return;
        slot = COMPANION_2;
        if (g.objects[COMPANION_2].kind != 0)
            return;
    }
    object_clear(slot);
    g.objects[slot].kind = KIND_COMPANION3;
}

/*
 * @routine 01BE:2CF RichterKind7End
 * WHAT IT DOES: Kind 7 ends: if a stage object caught it (kind7_caught), that is cleared with the item in hand; else, unless it
 * struck (KIND7_STRUCK), a kind 3 companion is made sure of; if it struck, the flag is cleared and a kind 3 companion in slot 1 or 2
 * is emptied. Then it is emptied.
 * WAITS: no.
 */
static void kind7_end(unsigned slot)
{
    unsigned companion;

    if (g.kind7_caught != 0) {
        g.kind7_caught = 0;
        ITEM_IN_HAND = 0;
        object_clear(slot);
        return;
    }
    if (KIND7_STRUCK(&g.objects[slot]) == 0) {
        player_claim_kind3_slot();
        object_clear(slot);
        return;
    }
    g.kind7_caught = 0;
    companion = COMPANION_1;
    if (g.objects[COMPANION_1].kind != KIND_COMPANION3)
        companion = COMPANION_2;
    if (companion == COMPANION_1 || g.objects[companion].kind == KIND_COMPANION3)
        object_clear(companion);
    object_clear(slot);
}

/*
 * @routine 01BE:301 RichterKind7Frame
 * WHAT IT DOES: Kind 7, held out by him while he attacks: emptied while he is hurt; ended when his step is not 1; at state 0,
 * once his animation reaches step 5, the frame for his state, sprite set 1, his facing, hitbox on, hit kind $0D, his place,
 * the next state; then the frame and his place each frame, and KIND7_STRUCK set the first time an enemy (slot $10 up) with a
 * striking hitbox tested it.
 * WAITS: no.
 */
void player_kind7_frame(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *him = richter();
    uint8_t hitter;

    if (him->state == STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (SUBSTATE(him) != PLAYER_STEP_ATTACK) {
        kind7_end(slot);
        return;
    }
    if (o->state == 0) {
        if (ANIMATION_AT(him) != KIND7_FRAME_STEP)
            return;
        o->frame = player_object_table8(POT_KIND7_FRAMES, him->state);
        o->sprite_set = SPRITE_SET_PLAYER_OBJECTS;
        player_object_from_player(slot);
        player_object_hitbox_on(slot);
        HIT_KIND(o) = KIND7_HIT_KIND;
        player_object_at_player_place(slot);
        player_object_next_state(slot);
        return;
    }
    o->frame = player_object_table8(POT_KIND7_FRAMES, him->state);
    if (KIND7_STRUCK(o) == 0) {
        hitter = HIT_BY_SLOT(o);
        if (hitter >= SLOT_FIRST_ENEMY && g.objects[hitter].hitbox_on >= STRIKING)
            KIND7_STRUCK(o)++;
    }
    player_object_at_player_place(slot);
}
