/*
 * hit.c: hitboxes, the hit test, and what an object does with the hits it has taken (ObjectHit, its score, its drop and
 * its sound). Written from src/rondo/object/hitbox_position.c, hit_test.c, hit_handling.c and hit_copies.c; the tables
 * are the object overlay's (data/object_tables.h), by `overlay`.
 */
#include <stdlib.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "system/fault.h"
#include "system/progress.h"
#include "video/view.h"
#include "world/world.h"

#define HIT_TEST_LAST_SLOT 0x57u        /* the objects the hit test runs on, from here down to OBJECT_FIRST_ENEMY */
#define HITBOX_FIRST_SIDE_BIT 0x80u     /* hitbox_on bit 7: tests the first other-side slot only, else the last */
#define OTHER_SIDE_LAST_SLOT 0x0Fu
#define DROP_MIN_HIT 5u                 /* a hit of this much or more can drop an item */
#define HURT_FLASH_ATTRIBUTE 0x86u     /* the sprite attribute (palette and priority bits, the engine's form) the hurt flash shows */

/* The X offset turned round when the object faces left: the byte's two's complement (hitbox_position.c: `~a + 1` on the byte, then
   the sign extended), so an offset of -128 stays -128. */
static int8_t faced_offset(const Object *o)
{
    return o->facing_left ? (int8_t)(0u - (uint8_t)o->hitbox_dx) : o->hitbox_dx;
}

/*
 * @routine 024F:413 ComputeHitboxPositions
 * @routine 05BF:725 ComputeHitboxPositionsLong
 * WHAT IT DOES: Works out where the hitbox centre of each of the first sixteen objects lies: its position plus the
 * hitbox's offset, the X offset turned round when the object faces left. The sums go to hitbox_pos.x and y
 * whole (16 bits, wrapping; the original's high byte is the OR of both sums' high bytes). An object
 * without a hitbox is passed over and its entry left as it was.
 * WAITS: no.
 */
void hitboxes_compute(void)
{
    for (unsigned slot = 0; slot < HITBOX_SLOTS; slot++) {
        const Object *o = &g.objects[slot];
        uint16_t x, y;

        if (o->hitbox_on == 0)
            continue;
        x = (uint16_t)(object_px_x(o) + faced_offset(o));
        y = (uint16_t)(object_px_y(o) + o->hitbox_dy);
        g.hitbox_pos.x[slot] = x;
        g.hitbox_pos.y[slot] = y;
    }
}

/*
 * @routine 024F:543 HitStoreHandler
 * @routine 05C0:055 HitStoreHandlerLong
 * WHAT IT DOES: What a hit does for the kinds that take the hit's value: the hit slot's value (its HIT_KIND) goes into the
 * object's hit-taken byte, and when the player's hit-taken byte was empty it is given the object's own two stored bytes
 * (the record's first byte as its hit-taken, its second as its health).
 * WAITS: no.
 */
void hit_store_handler(unsigned object, unsigned hit, const HitSpot *spot)
{
    (void)spot;
    g.objects[object].hit_taken = HIT_KIND(&g.objects[hit]);
    if (the_player()->hit_taken == 0) {
        the_player()->hit_taken = g.objects[object].touch_hit;
        the_player()->health = g.objects[object].touch_value;
    }
}

/*
 * @routine 024F:568 HitReportHandler
 * @routine 05C0:07A HitReportHandlerLong
 * @routine 0E00:07A ReportHitToStage
 * WHAT IT DOES: What a hit does for the kinds that report it: the hit's position (the object's hitbox centre's low
 * bytes and the other side's fourth hitbox position) go to the stage hit report, and the hit slot's value to the
 * object's hit-taken byte.
 * WAITS: no.
 */
void hit_report_handler(unsigned object, unsigned hit, const HitSpot *spot)
{
    g.stage_hit_report[0] = spot->x_in_screen;
    g.stage_hit_report[1] = spot->y_in_screen;
    g.stage_hit_report[2] = (uint8_t)g.hitbox_pos.x[3];
    g.stage_hit_report[3] = (uint8_t)g.hitbox_pos.y[3];
    g.objects[object].hit_taken = HIT_KIND(&g.objects[hit]);
}

/*
 * @routine 024F:466 HitTestObject
 * @routine 05BF:778 HitTestObjectLong
 * @routine 18CF:778 HitTestObjectLongB
 * WHAT IT DOES: Tests the object's hitbox against the hitboxes of the other side's sixteen slots (an object with bit 7 of
 * hitbox_on tests the first only, the rest the last down to the first) and, on the first overlap, records the object in
 * the slot's HIT_BY_SLOT and the slot in g.hit_slot, and runs the handler the hit's kind (the slot's HIT_KIND, from 1) names.
 * The hitbox is placed by its offsets (the X offset turned round when it faces left) and must lie on the first screen;
 * a slot is tested when its hitbox is on and lies on the first screen too; two hitboxes overlap when each axis's distance is
 * under the sum of the half sizes (the sums are bytes).
 * WAITS: no.
 */
/* What hit one of the player's things in another room of a joined map, whose slots are not the ones here when it is asked about. */
static bool elsewhere;
static struct {
    uint8_t slot;
    Object object;
} hitters[HITBOX_SLOTS];

void hits_elsewhere(bool on)
{
    elsewhere = on;
}

const Object *object_hit_by(const Object *o)
{
    unsigned number = (unsigned)(o - g.objects), slot = HIT_BY_SLOT(&g.objects[number]);

    if (number < HITBOX_SLOTS && slot != 0 && hitters[number].slot == slot)
        return &hitters[number].object;
    return &g.objects[fault_index("object_hit_by", "hit_by_slot", slot, OBJECT_SLOTS)];
}

/* How far apart the two are along an axis, and whether that is under `reach`. */
static bool within(int a, int b, uint8_t reach)
{
    return abs(a - b) < reach;
}

/* On the first screen down; or over its top, where the map goes on over it and he may have jumped there. */
static bool in_reach_down(uint16_t y)
{
    return y < 0x100 || ((int16_t)y < 0 && world_goes_on_above());
}

void hit_test_object(unsigned slot, HitHandler (*handler_of)(uint8_t kind))
{
    Object *o = &g.objects[slot];
    HitSpot spot;
    uint16_t x, y;
    uint8_t kind;
    unsigned start, other = 0;
    bool found = false;

    o->hit_taken = 0;
    if (o->hitbox_on == 0 || (o->hitbox_half_w | o->hitbox_half_h) == 0)
        return;
    x = (uint16_t)(object_px_x(o) + faced_offset(o));
    spot.x_in_screen = (uint8_t)x;
    if (!view_shows_x((int16_t)x))
        return;
    y = (uint16_t)(object_px_y(o) + o->hitbox_dy);
    spot.y_in_screen = (uint8_t)y;
    if (!in_reach_down(y))
        return;
    start = (o->hitbox_on & HITBOX_FIRST_SIDE_BIT) ? 0 : OTHER_SIDE_LAST_SLOT;
    for (unsigned n = 0; n <= start && !found; n++) {
        const Object *t;
        uint8_t wide, tall;

        other = start - n;
        t = &g.objects[other];
        if (t->hitbox_on == 0 || !view_shows_x((int16_t)g.hitbox_pos.x[other])
            || (!in_reach_down(g.hitbox_pos.y[other]) && !elsewhere))
            continue;
        wide = (uint8_t)(o->hitbox_half_w + t->hitbox_half_w);
        tall = (uint8_t)(o->hitbox_half_h + t->hitbox_half_h);
        if (!within((int16_t)x, (int16_t)g.hitbox_pos.x[other], wide))
            continue;
        if (!within((int16_t)y, (int16_t)g.hitbox_pos.y[other], tall))
            continue;
        found = true;
    }
    if (!found)
        return;
    HIT_BY_SLOT(&g.objects[other]) = (uint8_t)slot;
    g.hit_slot = (uint8_t)other;
    hitters[other].slot = elsewhere ? (uint8_t)slot : 0;
    if (elsewhere)
        hitters[other].object = *o;
    kind = HIT_KIND(&g.objects[other]);
    if (kind != 0) {
        HitHandler handler = handler_of(kind);

        if (handler)
            handler(slot, other, &spot);
    }
}

/*
 * @routine 024F:3F8 HitTestAllObjects
 * @routine 05BF:70A HitTestAllObjectsLong
 * WHAT IT DOES: One frame of hit testing: places the first sixteen hitboxes and tests the objects from $57 down to $10,
 * clearing the hit-taken byte of each whose invulnerable timer is running and counting that timer down.
 * WAITS: no.
 */
void hit_test_all(HitHandler (*handler_of)(uint8_t kind))
{
    hitboxes_compute();
    for (unsigned slot = HIT_TEST_LAST_SLOT; slot >= OBJECT_FIRST_ENEMY; slot--) {
        Object *o = &g.objects[slot];

        hit_test_object(slot, handler_of);
        if (o->invuln_timer != 0) {
            o->hit_taken = 0;
            o->invuln_timer--;
        }
    }
}

/*
 * @routine 0047:589 SoundIfOnFirstScreen
 * WHAT IT DOES: Plays a sound command if the object is on the first screen across and down.
 * WAITS: no.
 */
void object_sound_if_on_first_screen(uint8_t command, unsigned slot)
{
    if (view_shows_x(object_px_x_signed(&g.objects[slot])) && object_px_y(&g.objects[slot]) < 0x100u)
        sound_play(command);
}

/*
 * @routine 0259:2A3 ScoreForKind
 * @routine 0BF9:2A3 ScoreForKind0BF9 (stage 7's copy: the same code, its table from the overlay's places)
 * @routine 0519:2A3 ScoreForKind0519
 * @routine 05C9:2A3 ScoreForKind05C9
 * @routine 0729:2A3 ScoreForKind0729
 * @routine 07D9:2A3 ScoreForKind07D9
 * @routine 0889:2A3 ScoreForKind0889
 * @routine 0939:2A3 ScoreForKind0939
 * @routine 09E9:2A3 ScoreForKind09E9
 * @routine 0A99:2A3 ScoreForKind0A99
 * @routine 0B49:2A3 ScoreForKind0B49
 * @routine 0CA9:2A3 ScoreForKind0CA9
 * @routine 0D59:2A3 ScoreForKind0D59
 * @routine 0E09:2A3 ScoreForKind0E09
 * @routine 0EB9:2A3 ScoreForKind0EB9
 * @routine 0F69:2A3 ScoreForKind0F69
 * @routine 1019:2A3 ScoreForKind1019
 * @routine 10C9:2A3 ScoreForKind10C9
 * @routine 1179:2A3 ScoreForKind1179
 * @routine 12D9:2A3 ScoreForKind12D9
 * @routine 13F9:2A3 ScoreForKind13F9
 * @routine 1619:2A3 ScoreForKind1619
 * @routine 16C9:2A3 ScoreForKind16C9
 * @routine 18D9:2A3 ScoreForKind18D9
 * WHAT IT DOES: When the player's attack flags have bit 0 clear, adds the score the overlay's table gives for the
 * object's kind (less $20; a number, the original's two bytes of packed decimal) to the score; when that crosses the mark the score watches for, the player
 * gets an extra life.
 * WAITS: no.
 */
static void score_for_kind(unsigned slot, ObjectTablesStage stage)
{
    if (g.hit_attack_flags & 0x01)
        return;
    if (score_add_points(kind_score(stage, g.objects[slot].kind)))
        give_extra_life();
}

/*
 * @routine 0259:2C5 DropItemWhenHitF
 * @routine 0A99:2C5 DropItemWhenHitH (stage 6's copy: the same code, its tables at $AC44 and $AC4C)
 * @routine 0BF9:2C5 DropItemWhenHitC (stage 7's copy: the same code, its tables at $AC08 and $AC10)
 * @routine 0519:2FE PlayHitSoundB
 * @routine 07D9:2C5 DropItemWhenHitA
 * @routine 07D9:2FE PlayHitSoundC
 * @routine 0939:2C5 DropItemWhenHitB
 * @routine 0939:2FE PlayHitSoundD
 * @routine 09E9:2C5 DropItemWhenHitG
 * @routine 09E9:2FE PlayHitSoundE
 * @routine 0CA9:2C5 DropItemWhenHitI
 * @routine 0CA9:2FE PlayHitSoundG
 * @routine 0D59:2C5 DropItemWhenHitD
 * @routine 0D59:2FE PlayHitSoundH
 * @routine 0EB9:2FE PlayHitSoundI
 * @routine 1019:2FE PlayHitSoundJ
 * @routine 1179:2C5 DropItemWhenHitE
 * @routine 1179:2FE PlayHitSoundK
 * @routine 16C9:2FE PlayHitSoundL
 * @routine 0EB9:2C5 MaybeDropItemByPlayerDistance
 * @routine 1019:2C5 MaybeDropItemByPlayerDistance1019
 * @routine 0519:2C5 DropItemWhenHit0519
 * @routine 05C9:2C5 DropItemWhenHit05C9
 * @routine 0729:2C5 DropItemWhenHit0729
 * @routine 0889:2C5 DropItemWhenHit0889
 * @routine 0B49:2C5 DropItemWhenHit0B49
 * @routine 0E09:2C5 DropItemWhenHit0E09
 * @routine 0F69:2C5 DropItemWhenHit0F69
 * @routine 10C9:2C5 DropItemWhenHit10C9
 * @routine 12D9:2C5 DropItemWhenHit12D9
 * @routine 13F9:2C5 DropItemWhenHit13F9
 * @routine 1619:2C5 DropItemWhenHit1619
 * @routine 16C9:2C5 DropItemWhenHit16C9
 * @routine 18D9:2C5 DropItemWhenHit18D9
 * WHAT IT DOES: When the object has taken a hit of 5 or more and its hit-reaction bits 2 to 4 are not zero, may drop an
 * item: a random number under the limit the overlay's table gives for those bits less one picks the chance; the item
 * comes from the overlay's table, indexed by the player-distance sum's low nibble plus those bits less one times 16; it
 * starts in a free slot from $30 at the object's place.
 * WAITS: no.
 */
static void drop_item_when_hit(unsigned slot, ObjectTablesStage stage)
{
    const Object *o = &g.objects[slot];
    uint8_t bits, row, item;
    int free_slot;

    if (o->hit_taken < DROP_MIN_HIT)
        return;
    bits = (uint8_t)((o->hit_reaction >> 2) & 7);
    if (bits == 0)
        return;
    row = (uint8_t)(bits - 1);
    if (next_random(&g.random) >= drop_chance_limit(stage, row))
        return;
    item = drop_item_kind(stage, (uint8_t)((object_player_distance_sum(slot) & 0x0Fu) + (uint8_t)(row << 4)));
    free_slot = object_find_free_loose();
    if (free_slot >= 0)
        object_start_at_place(item, slot, (unsigned)free_slot);
}

/*
 * @routine 0259:2FE PlayHitSoundA
 * @routine 0A99:2FE PlayHitSoundM (stage 6's copy: the same code, its table at $AC7C)
 * @routine 0BF9:2FE PlayHitSoundF (stage 7's copy: the same code, its table at $AC40)
 * @routine 05C9:2FE PlayHitSound05C9
 * @routine 0729:2FE PlayHitSound0729
 * @routine 0889:2FE PlayHitSound0889
 * @routine 0B49:2FE PlayHitSound0B49
 * @routine 0E09:2FE PlayHitSound0E09
 * @routine 0F69:2FE PlayHitSound0F69
 * @routine 10C9:2FE PlayHitSound10C9
 * @routine 12D9:2FE PlayHitSound12D9
 * @routine 13F9:2FE PlayHitSound13F9
 * @routine 1619:2FE PlayHitSound1619
 * @routine 18D9:2FE PlayHitSound18D9
 * WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's hit-reaction ask for, when they are not zero and the
 * object is on the first screen: the overlay's table of sounds, indexed by those bits less one.
 * WAITS: no.
 */
static void play_hit_sound(unsigned slot, ObjectTablesStage stage)
{
    uint8_t bits = (uint8_t)((g.objects[slot].hit_reaction >> 5) & 7);

    if (bits != 0)
        object_sound_if_on_first_screen(hit_play_sound_command(stage, (uint8_t)(bits - 1)), slot);
}

/*
 * @routine 0259:186 ObjectHit
 * WHAT IT DOES: What an object does with the hits it has taken this frame (the handler every enemy's state runs): its two
 * attack marks are cleared; an object already marked dead (status bit 7) is left; the player's attacks (the attack flags'
 * bits 0 and 1) mark it and decide whether it is hit; a hit with damage shortens its health, flashes it and gives it its
 * hurt and invulnerable frames; when the health runs out, or an attack kills it outright, it records its event, scores,
 * may drop an item and plays its hit sound, then turns into the kind $9B plus its death number less one (or is cleared when
 * that number is 7), or, with no number, is marked dead and its hit state cleared.
 * WAITS: no.
 */
void object_hit(unsigned slot, ObjectTablesStage stage)
{
    Object *o = &g.objects[slot];
    bool kill_now = false;
    uint8_t number, damage;

    o->hit_status &= 0x9F;
    if ((o->hit_reaction & 0x03) != 0) {
        o->hit_reaction--;
        if ((o->hit_reaction & 0x03) == 0)
            o->sprite_attr = o->saved_attr;
    }
    if (o->hit_status & 0x80)
        return;
    if (g.hit_attack_flags & 0x01) {
        o->hit_status |= 0x20;
        kill_now = (o->loop_flags & 0x20) != 0;
    }
    if (!kill_now && (g.hit_attack_flags & 0x02)) {
        o->hit_status |= 0x40;
        kill_now = (o->loop_flags & 0x40) != 0;
    }
    if (!kill_now) {
        bool alive;

        if (object_health_none(o))
            return;
        if (o->hit_taken == 0)
            return;
        damage = hit_damage(stage, o->damage_row, o->hit_taken);
        if (damage == 0)
            return;
        o->invuln_timer = hit_invulnerable_frames(stage, o->hit_taken);
        o->hurt_timer = hit_hurt_frames(stage, o->hit_taken);
        o->saved_attr = o->sprite_attr;
        o->sprite_attr = HURT_FLASH_ATTRIBUTE;
        o->hit_reaction |= 0x03;
        alive = o->health >= damage;
        o->health = (uint8_t)(o->health - damage);
        if (alive) {
            object_sound_if_on_first_screen(hit_sound_command(stage, (uint8_t)((o->hit_status >> 3) & 0x03)), slot);
            return;
        }
    }
    (void)record_object_event(slot);
    score_for_kind(slot, stage);
    drop_item_when_hit(slot, stage);
    play_hit_sound(slot, stage);
    number = o->hit_status & 0x07;
    if (number == 0) {
        o->loop_flags &= 0xFB;
        o->pace = (uint8_t)((o->pace & 0x87) | 0x04);
        o->hit_status |= 0x80;
    } else if (number == 7) {
        object_clear(slot);
    } else {
        o->kind = (uint8_t)(number - 1 + 0x9B);
        o->state = 0;
    }
}
