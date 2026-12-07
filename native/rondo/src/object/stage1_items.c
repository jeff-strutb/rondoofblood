/*
 * stage1_items.c: what stage 1's objects of the common family do when an item is taken (the record's src/rondo/object/
 * stage_pickups.c, 0259:5DA to 0259:6DB, 025A:009): the table at $A56B names one handler for each kind from $83, the stage's
 * flash, its potion, its meat and its 1-up among them; the rest are the common ones (items.c).
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "object/item_views.h"
#include "object/object.h"
#include "system/channels.h"

/* hud/number_blend.c: BlendStageStockRows and BlendStageScoreAddRows. */
void stock_blend(void);

#define EFFECT_HEARTS_LAST 1u           /* the table's entries by the kind less $83: hearts to 1, score items to 5 */
#define EFFECT_SCORE_LAST 5u
#define EFFECT_FLASH 6u
#define EFFECT_POTION 7u
#define EFFECT_MEAT 8u
#define EFFECT_CHANGE_LAST 15u
#define EFFECT_EXTRA_LIFE 16u
#define SOUND_PICKUP 0x0Bu
#define SOUND_FLASH 0x50u
#define SOUND_EXTRA_LIFE 0x52u
#define FLASH_SCRIPT_SLOT 3u
#define FLASH_FRAMES 0x12u
#define ATTACK_FLASH_BIT 0x02u
#define POTION_INVINCIBLE 0x80u
#define HEALTH_FULL 0x5Cu               /* the player's health when full, and what a meat adds */
#define HEALTH_MEAT 0x28u
#define MEAT_SCORE_TIMER 3u             /* the score marker a meat becomes when the health is full: the 3rd entry of its table */
#define EXTRA_LIFE_SCORE_TIMER 4u
#define STOCK_MOST 99u

/* The screen flash object: the frames it has left. */
typedef OBJECT_OWN_VIEW { uint8_t count; } ScreenFlash;
OBJECT_OWN_FITS(ScreenFlash);
#define FLASH_COUNT(o) (OBJECT_OWN(ScreenFlash, o)->count)

/*
 * @routine 0259:675 StageFlashStart
 * WHAT IT DOES: Starts the screen flash unless one is running, in which case the object goes: sound $50, the sole script slot 3
 * with script 0, $12 frames, bit 1 of the attack flags set, the object's frame cleared and its state counted on.
 * WAITS: no.
 */
static void flash_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.stage_flash_active != 0) {
        object_clear(slot);
        return;
    }
    g.stage_flash_active = 1;
    sound_play(SOUND_FLASH);
    script_slot_start_sole(FLASH_SCRIPT_SLOT, 0);
    FLASH_COUNT(o) = FLASH_FRAMES;
    g.hit_attack_flags |= ATTACK_FLASH_BIT;
    o->frame = 0;
    o->state++;
}

/*
 * @routine 025A:009 StageFlashEnd
 * WHAT IT DOES: The flash's countdown: bit 1 of the attack flags cleared; when the object's frames run out the flash is over and
 * the object goes.
 * WAITS: no.
 */
void stage1_item_flash_end(unsigned slot)
{
    Object *o = &g.objects[slot];

    g.hit_attack_flags &= (uint8_t)~ATTACK_FLASH_BIT;
    if (--FLASH_COUNT(o) != 0)
        return;
    g.stage_flash_active = 0;
    object_clear(slot);
}

/*
 * @routine 0259:6A3 StagePickupPotion
 * WHAT IT DOES: The potion taken: sound $0B, the player's invincibility timer $80, the object cleared.
 * WAITS: no.
 */
static void potion(unsigned slot)
{
    sound_play(SOUND_PICKUP);
    g.invincible_timer = POTION_INVINCIBLE;
    object_clear(slot);
}

/*
 * @routine 0259:6B0 StagePickupMeat (no routine in the record: written from the disc's bytes at $A6B0)
 * @routine 09E9:6B0 HealAndClear
 * WHAT IT DOES: The meat taken: with the health full it is a score marker instead (sound $0B, kind $9F, the third points entry);
 * otherwise it gives $28 health, at most the full health, and goes.
 * WAITS: no.
 */
static void meat(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.player_health == HEALTH_FULL) {
        sound_play(SOUND_PICKUP);
        o->kind = 0x9F;
        MARKER_VALUE(o) = MEAT_SCORE_TIMER;
        o->state = 0;
        return;
    }
    g.player_health = (uint8_t)(g.player_health + HEALTH_MEAT);
    if (g.player_health >= HEALTH_FULL)
        g.player_health = HEALTH_FULL;
    object_clear(slot);
}

/*
 * @routine 0259:6DB StagePickupExtraLife
 * WHAT IT DOES: The 1-up taken: the object becomes the score marker (kind $9F, the fourth points entry, state 0),
 * extra_life_taken is 1, sound $52, one is added to the stock in decimal (held at 99), and the stock rows are blended.
 * WAITS: no.
 */
static void extra_life(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned stock;

    o->kind = 0x9F;
    MARKER_VALUE(o) = EXTRA_LIFE_SCORE_TIMER;
    o->state = 0;
    g.extra_life_taken = 1;
    sound_play(SOUND_EXTRA_LIFE);
    stock = (unsigned)g.stock + 1u;
    g.stock = (stock > STOCK_MOST) ? STOCK_MOST : (uint8_t)stock;       /* the stock a number, held at 99 */
    stock_blend();
}

/*
 * @routine 0259:56B (the table at $A56B: JumpByKindTable's)
 * WHAT IT DOES: What an item does when taken, by its kind less $83: hearts, score items, the screen flash, the potion, the
 * meat, a change into the next kind of its chain, and the 1-up.
 * WAITS: no.
 */
void stage1_item_effect(unsigned slot)
{
    unsigned index = (uint8_t)(g.objects[slot].kind - 0x83u) & 0x7Fu;

    if (index <= EFFECT_HEARTS_LAST)
        item_collect_hearts(slot);
    else if (index <= EFFECT_SCORE_LAST)
        item_collect_score(slot);
    else if (index == EFFECT_FLASH)
        flash_start(slot);
    else if (index == EFFECT_POTION)
        potion(slot);
    else if (index == EFFECT_MEAT)
        meat(slot);
    else if (index <= EFFECT_CHANGE_LAST)
        item_change_kind_from_table(slot);
    else if (index == EFFECT_EXTRA_LIFE) {
        extra_life(slot);
    } else {
        /* every overlay's dispatch reaches this with the entries $03 to $13, so the index is 0 to 16 */
        fprintf(stderr, "rondo: stage1_item_effect: index %u is past the table of 17 ($00 to $10)\n", index);
        exit(1);
    }
}
