/*
 * stage9s_kinds.c: stage 9's secret route's own smaller kinds (the overlay at sector 0F69), written from the overlay's bytes on the
 * disc: a block that breaks at a damaging hit, a falling thing turned to the player, a row of four pieces, a background piece that
 * follows the scroll at an eighth, the hanging things that fall, a clearer at the stage's third step, and three throwers of sparks.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage9s_tables.h"
#include "math/math.h"
#include "object/stage9s.h"
#include "player/player_terrain.h"

#define KIND_SPARK 0x9B
#define KIND_BREAK_PIECE 0xA4
#define KIND_ROW_PIECE 0xA6
#define KIND_SCATTER 0xAC
#define DAMAGING_HIT 5
#define SPARK_ATTR 0x10                 /* the sprite attribute its sparks and pieces take */

/* the kinds here that step a list read it by their own place 0 (@routine 0F6B:711) and count with place 1 */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* place 0: the list (0 to 6) it steps */
    uint8_t count;                      /* place 1: its wait */
} Stage9sListed;
OBJECT_OWN_FITS(Stage9sListed);

static Stage9sListed *listed(unsigned slot)
{
    return OBJECT_OWN(Stage9sListed, &g.objects[slot]);
}

/* @routine 0F6B:711: steps the list its place 0 names. */
static FrameStep step_own_list(unsigned slot)
{
    return object_play_list(slot, stage9s_list(listed(slot)->list));
}

/* @routine 0F6B:70B: the list from its start, stepped. */
static FrameStep restart_own_list(unsigned slot)
{
    g.objects[slot].anim_step = 0;
    g.objects[slot].anim_timer = 0;
    return step_own_list(slot);
}

/* A spark (kind $9B) in `to` at `from`'s place. */
static Object *spark_at(unsigned from, unsigned to)
{
    object_start_at_place(KIND_SPARK, from, to);
    return &g.objects[to];
}

/* @routine 0F6B:150: piece `n` (0 to 3) of a breaking block (kind $A4) in a free slot from $20, 40 lower, numbered n + 3, at its
   speeds. */
static void break_piece(unsigned slot, unsigned n)
{
    int to = object_find_free(0x20, 0x40);
    Object *p;
    Stage9sSpeed speed;

    if (to < 0)
        return;
    object_start_at_place(KIND_BREAK_PIECE, slot, (unsigned)to);
    p = &g.objects[to];
    /* B: the piece's place was copied from the block (object_start_at_place): its screens and fractions are the block's. */
    object_add_px_y_in_screen(p, 0x28);
    p->start_arg = (uint8_t)(n + 3u);
    speed = stage9s_break_speed(n);
    p->vx = speed.vx;
    p->vy = speed.vy;
}

/* @routine 0F6B:100 BreakIntoPiecesAtFifthHit: kind $21. Its record; at a damaging hit it is recorded, sound $12, it becomes the kind
   its start argument names (from its start, blinking $10 frames, 40 higher, frame 0) and, given a free slot from $50, a spark and
   four pieces. */
void stage9s_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->hit_taken < DAMAGING_HIT)
        return;
    (void)record_object_event(slot);
    sound_play(0x12);
    o->kind = o->start_arg;
    o->invuln_timer = 0x10;
    o->state = 0;
    /* B: the object keeps its own screens and fraction (it became a new kind in place); 40 up within the screen. */
    object_add_px_y_in_screen(o, 0xD8);
    o->frame = 0;
    to = object_find_free(0x50, 0x54);
    if (to < 0)
        return;
    (void)spark_at(slot, (unsigned)to);
    for (unsigned n = 0; n < 4; n++)
        break_piece(slot, n);
}

/* @routine 0F6B:19A LoadRecordFlipByPlayerThenFall: kind $24. Its record, its frame its start argument; left of the player it faces
   left and its X speed's bytes are turned over (not negated); then it falls. */
void stage9s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = o->start_arg;
        if ((object_side_of_player(slot) & 0x01u) != 0) {
            o->facing_left = 1;
            o->vx = (int16_t)~o->vx;
        }
        return;
    }
    object_apply_gravity(slot);
    object_apply_velocity(slot);
}

/* @routine 0F6B:07D LoadRecordSplitIntoFourAndClear: kind $25. The player's sprite flip $C0; its record, recorded; four pieces (kind
   $A6) in the next four slots at its place, the second and fourth with the pixel's bit 7 set, the third and fourth a screen right;
   then it goes. */
void stage9s_kind_25(unsigned slot)
{
    unsigned to = slot + 1u;

    g.objects[0].sprite_flip = 0xC0;
    (void)object_load_record(slot);
    (void)record_object_event(slot);
    object_start_at_place(KIND_ROW_PIECE, slot, to);
    to++;
    object_start_at_place(KIND_ROW_PIECE, slot, to);
    /* B: each piece's place is copied from the row's object, so its screens and fractions are that object's (the stream's); the pieces
       go half a screen (bit 7 of the pixel) and a screen (+$100) along it. */
    object_set_px_x(&g.objects[to], (uint16_t)(object_px_x(&g.objects[to]) | 0x80u));
    to++;
    object_start_at_place(KIND_ROW_PIECE, slot, to);
    object_set_px_x(&g.objects[to], (uint16_t)(object_px_x(&g.objects[to]) + 0x100u));
    to++;
    object_start_at_place(KIND_ROW_PIECE, slot, to);
    object_set_px_x(&g.objects[to], (uint16_t)((object_px_x(&g.objects[to]) + 0x100u) | 0x80u));
    object_clear(slot);
}

typedef OBJECT_OWN_VIEW {
    uint16_t start_x;                   /* where it started on the screen (the original's places 0 and 1, low byte first) */
} Stage9sParallax;
OBJECT_OWN_FITS(Stage9sParallax);

/* @routine 0F6B:0BF LoadRecordThenFollowScroll: kind $26. Its record, its start kept; then at its start moved by an eighth of the
   scroll's X (its first two screens), less the scroll. */
void stage9s_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sParallax *p = OBJECT_OWN(Stage9sParallax, o);
    uint16_t scroll = scroll_level_x(0);
    uint16_t x;

    if (o->state == 0) {
        (void)object_load_record(slot);
        p->start_x = (uint16_t)(object_px_x(o));
        return;
    }
    x = (uint16_t)(p->start_x + (((g.x_hi_screen[0] & 1u) << 8 | scroll_px_in_screen(g.scroll_x[0])) >> 3));
    x = (uint16_t)(x - scroll);
    object_set_px_x(o, x);              /* the whole pixel, the fraction kept */
}

/* @routine 0F6B:72F LoadRecordFrameByKindThenFall: kind $29. Its record in sprite set 4, its frame and wait by its start argument;
   at the wait's end the fifth (argument 4) keeps the CD playing and fades the music; after it, it falls. */
void stage9s_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sListed *h = listed(slot);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 4;
        o->frame = stage9s_hanging_frame(o->start_arg);
        h->count = stage9s_hanging_wait(o->start_arg);
        return;
    }
    if (h->count != 0) {
        if (--h->count == 0 && o->start_arg == 4) {
            g.stage_flags |= 0x10u;
            sound_fade_music();
        }
        return;
    }
    object_apply_velocity_y(slot);
    object_apply_gravity(slot);
}

/* @routine 0F6B:1CA LoadRecordThenClearAtSubStep3: kind $2A. Its record; at the stage's step 3 the player's sprite flip 0, and it
   goes. */
void stage9s_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (g.sub_step != 3)
        return;
    g.objects[0].sprite_flip = 0;
    object_clear(slot);
}

/* @routine 0F6B:776 ThrownPieceThenScatterAndLeave: kind $2B. Its record, 8 right and 8 up, list 3; it falls on its list to Y $D0,
   where it stands (an 8 by 8 hitbox), sends four scatterers (kind $AC, numbered) in free slots from $30, sound $26, list 4; then
   every fourth count a spark at random speeds in the first empty slot of $50 to $54; at its list's end it goes. */
void stage9s_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sListed *t = listed(slot);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->vx = 0x0800;         /* state 0: the piece was started in an emptied slot, both speeds 0 */
        object_apply_velocity_x(slot);
        o->vy = (int16_t)0xF800;
        object_apply_velocity_y(slot);
        o->vy = 0;
        t->list = 3;
        return;
    }
    if (o->state == 1) {
        object_apply_velocity_y(slot);
        object_apply_gravity(slot);
        if (object_px_y_in_screen(o) < 0xD0) {
            (void)step_own_list(slot);
            return;
        }
        /* B: it fell under gravity: its Y screen and fraction are run-time state; it stops on the line within the screen. */
        object_set_px_y_in_screen(o, 0xD0);
        o->hitbox_half_w = 8;
        o->hitbox_half_h = 8;
        for (uint8_t n = 0; n != 4; n++) {
            int to = object_find_free(0x30, 0x40);

            if (to < 0)
                break;
            object_start_at_place(KIND_SCATTER, slot, (unsigned)to);
            g.objects[to].start_arg = n;
        }
        sound_play(0x26);
        o->state++;
        t->list++;
        (void)restart_own_list(slot);
        return;
    }
    if ((g.wave_counter & 0x03u) == 0) {
        for (unsigned to = 0x50; to < 0x55; to++) {
            Object *s;

            if (g.objects[to].kind != 0)
                continue;
            object_clear(to);
            s = spark_at(slot, to);
            s->vx = (int16_t)(uint16_t)((uint16_t)(uint8_t)((next_random(&g.random) & 0x0Fu) - 7u) << 8);       /* object_clear just emptied the slot: fractions 0 */
            object_apply_velocity_x(to);
            s->vy = (int16_t)(uint16_t)((uint16_t)(uint8_t)((next_random(&g.random) & 0x0Fu) - 0x0Fu) << 8);
            object_apply_velocity_y(to);
            break;
        }
    }
    if (step_own_list(slot) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/* @routine 0F6C:0D5: rising no more, its attribute $10; every fourth count a spark in a free slot from $20, 8 down and a step along
   X by its start argument. */
static void drop_trail(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *s;
    int to;

    if (o->vy < 0)
        return;
    o->sprite_attr = SPARK_ATTR;
    if ((g.wave_counter & 0x03u) != 0)
        return;
    to = object_find_free(0x20, 0x40);
    if (to < 0)
        return;
    s = spark_at(slot, (unsigned)to);
    s->vy = 0x0800;         /* object_find_free emptied the slot: Y fraction 0 */
    object_apply_velocity_y((unsigned)to);
    s->vx = stage9s_drop_spark_vx(o->start_arg);
    object_apply_velocity_x((unsigned)to);
    s->sprite_attr = SPARK_ATTR;
}

/* @routine 0F6C:024 DroppingPieceStep: kind $2C. Its record; by its start argument its list, facing, a first step and speeds; it
   arcs ($10 a frame down) trailing sparks; falling onto the floor (the map 8 below it) it stands on it, sends a spark there, and after
   6 frames goes.
   @routine 0F6C:111 CountDownThenClearOnTimer */
void stage9s_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sListed *d = listed(slot);
    Stage9sSpeed speed;
    TerrainPoint at;
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        d->list = stage9s_drop_list(o->start_arg);
        o->facing_left = stage9s_drop_facing(o->start_arg);
        o->vx = stage9s_drop_step_x(o->start_arg);       /* state 0: the speed was 0, the table holds the whole step */
        object_apply_velocity_x(slot);
        speed = stage9s_drop_speed(o->start_arg);
        o->vx = speed.vx;
        o->vy = speed.vy;
        return;
    }
    if (o->state != 1) {
        if (--d->count == 0)
            object_clear(slot);
        return;
    }
    (void)step_own_list(slot);
    drop_trail(slot);
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
    o->vy = (int16_t)(o->vy + 0x10);
    if (o->vy < 0)
        return;
    at = stage_tile_read((uint16_t)(object_px_x(o)),
                         (uint16_t)((object_px_y(o)) + 8u));
    if ((at.answer & 0x01u) == 0)
        return;
    /* B: it fell under gravity: its Y screen and fraction are run-time state; it is lifted out of the ground within the screen. */
    object_set_px_y_in_screen(o, (uint8_t)(object_px_y_in_screen(o) - at.down));
    to = object_find_free(0x30, 0x40);
    if (to >= 0)
        /* B: the spark's place was copied from the object (spark_at), so its screens and fractions are the object's. */
        object_add_px_y_in_screen(spark_at(slot, (unsigned)to), 8);
    d->count = 6;
    o->hitbox_on = 0;
    o->sprite_attr = SPARK_ATTR;
    o->state++;
}

/* @routine 0F6C:1A8: on the counts its start argument names, a spark in a free slot from $20, 8 right and 8 down. */
static void shard_spark(unsigned slot)
{
    Object *s;
    int to;

    if ((g.objects[slot].start_arg & 0x03u) != (g.wave_counter & 0x03u))
        return;
    to = object_find_free(0x20, 0x40);
    if (to < 0)
        return;
    s = spark_at(slot, (unsigned)to);
    s->vx = 0x0800;         /* object_find_free emptied the slot: fractions 0 */
    object_apply_velocity_x((unsigned)to);
    s->vy = 0x0800;
    object_apply_velocity_y((unsigned)to);
    s->sprite_attr = SPARK_ATTR;
}

/* @routine 0F6C:135 ShardByArgArc0F6C: kind $31. Its record, attribute $10; its frame, a first step and speeds by its start argument;
   it arcs ($10 a frame down, its fall held under 3 pixels a frame), sparking while it falls. */
void stage9s_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sSpeed speed;
    int8_t vy_high;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_attr = SPARK_ATTR;
        o->frame = stage9s_shard_frame(o->start_arg);
        o->vx = stage9s_shard_step_x(o->start_arg);      /* state 0: both speeds 0, the tables hold the whole steps */
        o->vy = stage9s_shard_step_y(o->start_arg);
        object_apply_velocity_x(slot);
        object_apply_velocity_y(slot);
        speed = stage9s_shard_speed(o->start_arg);
        o->vx = speed.vx;
        o->vy = speed.vy;
        return;
    }
    vy_high = (int8_t)(o->vy >> 8);
    if (vy_high >= 1)
        shard_spark(slot);
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
    o->vy = (int16_t)(o->vy + 0x10);
    vy_high = (int8_t)(o->vy >> 8);
    if (vy_high >= 3)
        o->vy = (int16_t)((o->vy >> 8) * 0x100);      /* the fall held to its whole part */
}

typedef OBJECT_OWN_VIEW {
    uint8_t unused;                     /* place 0 */
    uint8_t count;                      /* place 1: its wait */
    uint8_t unused_2_to_7[6];
    uint16_t angle;                     /* places 8 (high) and 9 (low): its sway's angle, 8.8 */
} Stage9sSway;
OBJECT_OWN_FITS(Stage9sSway);

/* @routine 0F6D:382 RiseSwayThenGo0F6D: kind $30. Its record, sprite set 8, frame 4; it sinks ($80 a frame) swaying (its X speed the
   cosine of its angle, which turns on $0280 a frame) to Y $C4, where it rests with attribute $10 for $10 frames, then goes. */
void stage9s_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sSway *s = OBJECT_OWN(Stage9sSway, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 8;
        o->frame = 4;
        return;
    }
    if (o->state != 1) {
        if (--s->count == 0)
            object_clear(slot);
        return;
    }
    if (object_px_y_in_screen(o) >= 0xC4) {
        /* B: it fell under gravity: its Y screen and fraction are run-time state; it stops on the line within the screen. */
        object_set_px_y_in_screen(o, 0xC4);
        o->sprite_attr = SPARK_ATTR;
        s->count = 0x10;
        o->state++;
        return;
    }
    o->vx = (int16_t)(uint16_t)(scale_by_cosine((uint8_t)(s->angle >> 8), 0x0100) >> 8);
    o->vy = 0x0080;
    s->angle = (uint16_t)(s->angle + 0x0280u);
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
}

/* @routine 0F6D:3F3 LoadRecordOrBurstWhenFlagged: kind $2D. Its record; dead, sound $16, two pieces (kind $AE, numbered 0 and 1) in
   slots $52 and $53 and a burst (kind $9C) in slot $54 at its place; then it goes. */
void stage9s_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if ((o->hit_status & 0x80u) == 0)
        return;
    sound_play(0x16);
    object_clear(0x52);
    object_start_at_place(0xAE, slot, 0x52);
    object_clear(0x53);
    object_start_at_place(0xAE, slot, 0x53);
    g.objects[0x53].start_arg = 1;
    object_clear(0x54);
    object_start_at_place(0x9C, slot, 0x54);
    object_clear(slot);
}

/* @routine 0F6D:42D PieceArcThenRest0F6D: kind $2E. Its record, not hit-tested; its frame and speeds by its start argument (turned
   when left of the player); it arcs to its floor, where it rests with attribute $10 for $10 frames, sending a spark, then goes. A
   spark with no free slot from $20 goes into slot $40, as the original's finder left it. */
void stage9s_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sListed *p = listed(slot);
    Stage9sSpeed speed;
    uint8_t floor;
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->hitbox_on = 0;
        o->frame = stage9s_piece_frame(o->start_arg);
        speed = stage9s_piece_speed(o->start_arg);
        o->vx = speed.vx;
        o->vy = speed.vy;
        if ((object_side_of_player(slot) & 0x01u) != 0)
            object_negate_velocity_x(slot);
        return;
    }
    if (o->state != 1) {
        if (--p->list == 0)
            object_clear(slot);
        return;
    }
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
    object_apply_gravity(slot);
    if (o->vy < 0)
        return;
    floor = stage9s_piece_floor(o->start_arg);
    if (object_px_y_in_screen(o) < floor)
        return;
    /* B: it fell under gravity: its Y screen and fraction are run-time state; it stops on its floor within the screen. */
    object_set_px_y_in_screen(o, floor);
    p->list = 0x10;
    o->sprite_attr = SPARK_ATTR;
    o->state++;
    to = object_find_free(0x20, 0x40);
    (void)spark_at(slot, to < 0 ? 0x40u : (unsigned)to);
}

/* @routine 0F6D:4B6 ShardUpThenRest0F6D: kind $2F. Its record, 16 up, speeds by a random pick, frame 4; it arcs and once falling
   becomes kind $83 from its start, still. */
void stage9s_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sSpeed speed;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->vy = (int16_t)0xF000;         /* state 0: Y speed 0 */
        object_apply_velocity_y(slot);
        speed = stage9s_rising_speed(next_random(&g.random) & 0x03u);
        o->vy = speed.vy;
        o->vx = speed.vx;
        o->frame = 4;
        return;
    }
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
    object_apply_gravity(slot);
    if ((int8_t)(o->vy >> 8) <= 0)
        return;
    o->kind = 0x83;
    o->state = 0;
    o->substate = 0;
    o->vx = 0;
    o->vy = 0;
}
