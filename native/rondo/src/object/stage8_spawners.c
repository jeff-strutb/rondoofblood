/*
 * stage8_spawners.c: stage 8's senders and short-lived objects (the record's stage08_calls_c.c, sectors 0D5D, 0D5F and 0D60): kind $46
 * sends kind $C5 with a rider (kind $2E), kind $51 sends kind $4F on a timer, kind $55 plays a list keeping another object's Y for a
 * while, and kind $5E rises once hit enough and becomes kind $AF.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8_tables.h"
#include "math/math.h"
#include "object/stage8.h"

#define FREE_FIRST_SLOT 0x30u
#define FREE_END_SLOT 0x40u

/* ---- kind $46: the sender of kind $C5 ---- */

#define KIND_SENT 0xC5
#define KIND_RIDER 0x2E
#define FIXED_X 0x90                    /* with a start argument the one sent is put here, on the first screen */
#define FIXED_Y 0x08
#define FIRST_SCREEN_END 0x0100u        /* a pixel position from here on is off the first screen */
#define BELOW_TOP 0x40                  /* a table Y with bit 7 clear: this far below the scroll's top */

/* @routine 0D60:4FB SpawnKindC5WhenClear0D60 (kind_c5_short, stage08_calls_c.c:4468-4492): whether a kind $C5 on the first screen across
   lies above the screen (Y negative), or on the first screen down has not yet reached the X and Y given. */
static bool sent_one_short(uint8_t min_x, uint8_t min_y)
{
    for (unsigned other = OBJECT_FIRST_ENEMY; other < OBJECT_END; other++) {
        const Object *p = &g.objects[other];

        if (p->kind != KIND_SENT || object_px_x(p) >= FIRST_SCREEN_END)
            continue;
        if (object_above_screen(p))
            return true;
        if (object_px_y(p) >= FIRST_SCREEN_END)
            continue;
        if (object_px_x(p) < min_x || object_px_y(p) < min_y)
            return true;
    }
    return false;
}

/* The place and start argument of the one sent, from the tables by the scroll's Y over 8. */
static void place_by_scroll(Object *sent)
{
    uint16_t scroll = scroll_level_y(0);
    Stage8SendPlace place = stage8_sender_place((uint8_t)(scroll >> 3));

    object_set_px_x_in_screen(sent, place.x_in_screen);
    if (place.below_scroll_top)
        object_set_px_y(sent, (uint16_t)(BELOW_TOP - scroll));
    else
        object_set_px_y(sent, (uint16_t)place.y);
    sent->start_arg = place.arg;
}

/*
 * @routine 0D60:4FB SpawnKindC5WhenClear0D60
 * WHAT IT DOES: Kind $46. In state 0 loads its record and moves a screen up. Then, while no way out is asked for (exit_route 0) and
 * every kind $C5 on the first screen has come on to the X and Y its start argument gives, it sends a kind $C5 at its place from a
 * free slot from $30: with a start argument at X $90, Y 8, argument 1; else where the tables by the scroll's Y put it, and then,
 * three times in four at random, a rider (kind $2E) on it from a free slot from $30 (the first case always has the rider).
 */
void stage8_kind_46(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *sent;
    int to, rider;

    if (o->state == 0) {
        (void)object_load_record(slot);
        object_set_px_y(o, (uint16_t)(object_px_y(o) - 0x100u));
        return;
    }
    if (exit_route_asked(g.exit_route))
        return;
    if (sent_one_short(stage8_sender_min_x(o->start_arg), stage8_sender_min_y(o->start_arg)))
        return;
    to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
    if (to < 0)
        return;
    object_start_at_place(KIND_SENT, slot, (unsigned)to);
    sent = &g.objects[to];
    if (o->start_arg != 0) {
        object_set_px_y(sent, FIXED_Y);
        object_set_px_x_in_screen(sent, FIXED_X);
        sent->start_arg = 1;
    } else {
        place_by_scroll(sent);
        if ((next_random(&g.random) & 0x03u) == 0)
            return;
    }
    rider = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
    if (rider < 0)
        return;
    object_start_at_place(KIND_RIDER, slot, (unsigned)rider);
    OBJECT_OWN(Stage8Rider, &g.objects[rider])->owner = (uint8_t)to;
}

/* ---- kind $51: the sender of kind $4F ---- */

#define KIND_ROAMER 0x4F
#define GROUP_A 0x20u                   /* a group of slots: the first and the one seven after it */
#define GROUP_B 0x28u
#define GROUP_LAST 7u

/* Kind $51's own state: the frames to its next send. */
typedef OBJECT_OWN_VIEW { uint16_t wait; } Stage8Sender4F;
OBJECT_OWN_FITS(Stage8Sender4F);

static bool group_free(unsigned first)
{
    return (g.objects[first].kind | g.objects[first + GROUP_LAST].kind) == 0;
}

/*
 * @routine 0D5F:102 SpawnKind4FOnTimer0D5F
 * WHAT IT DOES: Kind $51. In state 0 loads its record. Then counts its wait down; at 0 sends a kind $4F at its place: into slot $20
 * (start argument 0) when slots $20 and $27 are empty, or, with its own start argument 0, into slot $28 (start argument 1) when $28
 * and $2F are; and waits again by its start argument. With no group free it waits the shorter time its start argument gives.
 */
void stage8_kind_51(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Sender4F *s = OBJECT_OWN(Stage8Sender4F, o);
    unsigned first = 0;
    uint8_t group = 0;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (s->wait != 0) {
        s->wait--;
        return;
    }
    if (group_free(GROUP_A)) {
        first = GROUP_A;
    } else if (o->start_arg == 0) {
        group = 1;
        if (group_free(GROUP_B))
            first = GROUP_B;
    }
    if (first == 0) {
        s->wait = stage8_spawner_retry(o->start_arg);
        return;
    }
    object_clear(first);
    object_start_at_place(KIND_ROAMER, slot, first);
    g.objects[first].start_arg = group;
    s->wait = stage8_spawner_wait(o->start_arg);
}

/* ---- kind $55: a list played at another object's Y ---- */

#define FOLLOW_SPRITE_SET_BASE 3
#define FOLLOW_FRAMES 0x28

/*
 * @routine 0D5F:70F AnimateFollowingYForCount0D5F
 * @routine 0D5F:5DA KeepYOfWorkFSlot0D5F
 * WHAT IT DOES: Kind $55. In state 0 loads its record, its sprite set its pick plus 3 and its frames $28. Then plays the list its
 * pick names and counts its frames down, going at 0; else takes the Y (low byte) of the object it keeps to, and goes when that one is
 * in state 4.
 */
void stage8_kind_55(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Follower *f = OBJECT_OWN(Stage8Follower, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = (uint8_t)(f->pick + FOLLOW_SPRITE_SET_BASE);
        f->frames = FOLLOW_FRAMES;
        return;
    }
    (void)object_play_list(slot, stage8_follower_list(f->pick));
    if (--f->frames == 0) {
        object_clear(slot);
        return;
    }
    stage8_keep_owner_y(slot);
}

/* ---- kind $5E: rises once hit, and becomes kind $AF ---- */

#define RISE_SPRITE_SET 6
#define RISE_FRAME 0x0C
#define RISE_HITBOX_DY (-0x10)
#define HITS_TO_RISE 5
#define RISE_SOUND 0x3A
#define RISE_TO_Y 0x58
#define KIND_RISEN 0xAF

/*
 * @routine 0D5D:2EC RiseToY58AfterHits0D5D
 * @routine 0D5D:2E3 StartFrameCHitUp0D5D
 * @routine 0D5D:208 StartFrameC0D5D
 * WHAT IT DOES: Kind $5E. In state 0 loads its record with sprite set 6, frame $0C and its hit box $10 up. In state 1, once a hit of
 * 5 or more lands, sounds $3A and goes on. Then rises a pixel one frame in four of the wave counter until Y $58 (low byte), where it
 * becomes kind $AF in state 0.
 */
void stage8_kind_5e(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = RISE_SPRITE_SET;
        o->frame = RISE_FRAME;
        o->hitbox_dy = RISE_HITBOX_DY;
        return;
    }
    if (o->state == 1) {
        if (o->hit_taken >= HITS_TO_RISE) {
            sound_play(RISE_SOUND);
            o->state++;
        }
        return;
    }
    if (g.wave_counter & 0x03u)
        return;
    if (object_px_y_in_screen(o) == RISE_TO_Y) {
        o->kind = KIND_RISEN;
        o->state = 0;
        o->substate = 0;
        return;
    }
    object_add_px_y_in_screen(o, -1);   /* DEC8 of the Y low byte alone: RiseToY58AfterHits0D5D stage08_calls_c.c:2432 */
}
